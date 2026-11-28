#include "ui.h"
#include "backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <locale.h>
#include <signal.h>
#include <sys/stat.h>

static void on_signal(int sig)
{
    (void)sig;
    backend_cleanup();
    _exit(0);
}

/* ── Restore environment variables from --env-VAR=VALUE args ────────── */

static int restore_env(int *argc, char ***argv)
{
    int new_argc = 0;
    char **new_argv = malloc(*argc * sizeof(char *));
    if (!new_argv) return -1;

    for (int i = 0; i < *argc; i++) {
        if (strncmp((*argv)[i], "--env-", 6) == 0) {
            const char *eq = strchr((*argv)[i] + 6, '=');
            if (eq && eq > (*argv)[i] + 6) {
                int namelen = (int)(eq - ((*argv)[i] + 6));
                char name[256];
                if (namelen < (int)sizeof(name)) {
                    memcpy(name, (*argv)[i] + 6, namelen);
                    name[namelen] = '\0';
                    setenv(name, eq + 1, 1);
                }
            }
        } else {
            new_argv[new_argc++] = (*argv)[i];
        }
    }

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
        "DBUS_SESSION_BUS_ADDRESS", "XDG_CONFIG_HOME", "HOME",
        "TUXTIMINGS_AOD_RMP", "TUXTIMINGS_NCT_FORCE_ID", NULL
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

    /* Prefer installed path for polkit policy match — but never an older
     * build than the one being run, or dev builds silently launch the stale
     * system copy. */
    const char *installed = "/opt/TuxTimings/bin/tuxtimings";
    struct stat st_self, st_inst;
    if (access(installed, X_OK) == 0 &&
        stat(self, &st_self) == 0 && stat(installed, &st_inst) == 0 &&
        st_inst.st_mtim.tv_sec >= st_self.st_mtim.tv_sec)
        new_argv[n++] = (char *)installed;
    else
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

int main(int argc, char *argv[])
{
    signal(SIGTERM, on_signal);
    signal(SIGINT,  on_signal);

    restore_env(&argc, &argv);
    elevate_if_necessary(argc, argv);

    /* Force C locale for numeric formatting (dots, not commas) */
    setlocale(LC_NUMERIC, "C");

    if (!backend_is_supported()) {
        fprintf(stderr, "TuxTimings: ryzen_smu driver not found at /sys/kernel/ryzen_smu_drv/\n"
                        "Please install the ryzen_smu kernel module.\n");
        return 1;
    }

    GtkApplication *app = ui_create(argc, argv);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    backend_cleanup();
    return status;
}
