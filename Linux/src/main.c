#include "ui.h"
#include "backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <locale.h>
#include <signal.h>

static void on_signal(int sig)
{
    backend_cleanup();          /* async-signal-safe: fork/execl/waitpid */
    _exit(128 + sig);
}

/* ── Restore environment variables from --env-VAR=VALUE args ────────── */

/* Only these variables may be forwarded through pkexec. Anything else
 * (LD_PRELOAD, PATH, GTK_MODULES, GIO_EXTRA_MODULES, ...) would let an
 * unprivileged caller inject code into the root process. */
static const char *const ENV_ALLOWLIST[] = {
    "DISPLAY", "WAYLAND_DISPLAY", "XDG_RUNTIME_DIR", "XAUTHORITY",
    "DBUS_SESSION_BUS_ADDRESS", "GDK_BACKEND",
    "TUXTIMINGS_AOD_RMP", "TUXTIMINGS_NCT_FORCE_ID",
    NULL
};
/* HOME and XDG_CONFIG_HOME are deliberately NOT forwarded: with them the
 * root process writes root-owned caches (GL shader cache, fontconfig, GTK
 * state) into the user's home, which the user then cannot update. */

static int env_name_allowed(const char *name)
{
    for (int i = 0; ENV_ALLOWLIST[i]; i++)
        if (strcmp(name, ENV_ALLOWLIST[i]) == 0) return 1;
    return 0;
}

static int restore_env(int *argc, char ***argv)
{
    int new_argc = 0;
    char **new_argv = malloc((*argc + 1) * sizeof(char *));
    if (!new_argv) return -1;

    /* Only honour forwarded env when we are already root (i.e. re-exec'd by
     * pkexec). When unprivileged, --env- args are dropped and
     * elevate_if_necessary() regenerates them from the real environment. */
    int apply = geteuid() == 0;

    for (int i = 0; i < *argc; i++) {
        if (strncmp((*argv)[i], "--env-", 6) == 0) {
            const char *eq = strchr((*argv)[i] + 6, '=');
            if (apply && eq && eq > (*argv)[i] + 6) {
                int namelen = (int)(eq - ((*argv)[i] + 6));
                char name[256];
                if (namelen < (int)sizeof(name)) {
                    memcpy(name, (*argv)[i] + 6, namelen);
                    name[namelen] = '\0';
                    if (env_name_allowed(name))
                        setenv(name, eq + 1, 1);
                }
            }
        } else {
            new_argv[new_argc++] = (*argv)[i];
        }
    }
    new_argv[new_argc] = NULL;

    *argc = new_argc;
    *argv = new_argv;
    return 0;
}

/* ── Elevate to root via pkexec if not already root ─────────────────── */

static void elevate_if_necessary(int argc, char **argv)
{
    if (geteuid() == 0) return;

    /* Build argv for pkexec: pkexec <self> --env-VAR=VALUE ... [original args] */
    const char *env_vars[] = {
        "DISPLAY", "WAYLAND_DISPLAY", "XDG_RUNTIME_DIR", "XAUTHORITY",
        "DBUS_SESSION_BUS_ADDRESS", "TUXTIMINGS_AOD_RMP", "TUXTIMINGS_NCT_FORCE_ID", NULL
    };

    /* Count env args */
    int env_count = 0;
    for (int i = 0; env_vars[i]; i++) {
        if (getenv(env_vars[i])) env_count++;
    }

    /* +3: pkexec, self, NULL; +argc for original args;
     * +1 extra for the conditional --env-GDK_BACKEND=wayland entry */
    int total = 2 + env_count + 1 + (argc - 1) + 1;
    char **new_argv = malloc(total * sizeof(char *));
    if (!new_argv) return;

    int n = 0;
    new_argv[n++] = "pkexec";

    /* Get self path */
    char self[4096];
    ssize_t len = readlink("/proc/self/exe", self, sizeof(self) - 1);
    if (len <= 0) { free(new_argv); return; }
    self[len] = '\0';

    /* Elevate this very binary. (Previously the installed
     * /opt/TuxTimings/bin/tuxtimings was preferred whenever present, so
     * running a development build silently ran the installed version. The
     * installed launcher calls pkexec on the /opt path itself, which is what
     * the polkit policy matches.) */
    new_argv[n++] = self;

    /* Add env forwarding args */
    char env_bufs[16][512];
    int ei = 0;
    for (int i = 0; env_vars[i] && ei < 16; i++) {
        const char *val = getenv(env_vars[i]);
        if (val) {
            snprintf(env_bufs[ei], sizeof(env_bufs[ei]), "--env-%s=%s", env_vars[i], val);
            new_argv[n++] = env_bufs[ei];
            ei++;
        }
    }

    /* If on Wayland, forward that hint */
    if (getenv("WAYLAND_DISPLAY") && ei < 16) {
        snprintf(env_bufs[ei], sizeof(env_bufs[ei]), "--env-GDK_BACKEND=wayland");
        new_argv[n++] = env_bufs[ei++];
    }

    /* Copy original args (skip argv[0]) */
    for (int i = 1; i < argc; i++)
        new_argv[n++] = argv[i];
    new_argv[n] = NULL;

    execvp("pkexec", new_argv);
    /* If execvp returns, pkexec failed */
    perror("pkexec");
    free(new_argv);
    exit(1);
}

/* ── Main ───────────────────────────────────────────────────────────── */

/* As root, GTK cannot connect to the user's D-Bus session bus (the bus
 * rejects other UIDs) and logs "Unable to acquire session bus" on every
 * start. It is harmless - the app does not use D-Bus - but users report it
 * as an error (GitHub #12, #13), so drop exactly that message when root. */
static GLogWriterOutput log_writer(GLogLevelFlags level, const GLogField *fields,
                                   gsize n_fields, gpointer user_data)
{
    if (geteuid() == 0 && (level & G_LOG_LEVEL_WARNING)) {
        for (gsize i = 0; i < n_fields; i++) {
            if (strcmp(fields[i].key, "MESSAGE") == 0 && fields[i].length < 0 &&
                strstr((const char *)fields[i].value, "Unable to acquire session bus"))
                return G_LOG_WRITER_HANDLED;
        }
    }
    return g_log_writer_default(level, fields, n_fields, user_data);
}

int main(int argc, char *argv[])
{
    g_log_set_writer_func(log_writer, NULL, NULL);
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGHUP,  &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);

    restore_env(&argc, &argv);
    elevate_if_necessary(argc, argv);

    /* Running as root from here on: never resolve helpers (dmidecode,
     * modprobe) through a caller-influenced PATH. */
    setenv("PATH", "/usr/sbin:/usr/bin:/sbin:/bin", 1);

    /* Force C locale for numeric formatting (dots, not commas) */
    setlocale(LC_NUMERIC, "C");

    if (!backend_is_supported()) {
        fprintf(stderr, "TuxTimings: ryzen_smu driver not found at /sys/kernel/ryzen_smu_drv/\n"
                        "Please install the ryzen_smu kernel module.\n");
        backend_cleanup();      /* unload ryzen_smu if we loaded it */
        return 1;
    }

    GtkApplication *app = ui_create(argc, argv);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    backend_cleanup();
    return status;
}
