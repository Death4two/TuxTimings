CC       = gcc
PKG      = gtk4
# CPU-specific flags. Default targets the build machine; packagers should use
# a portable baseline, e.g. `make ARCHFLAGS="-march=x86-64-v3 -mclflushopt"`
# (bench.c needs AVX2 + clflushopt at compile time; AVX-512 is dispatched at
# runtime via target attributes + __builtin_cpu_supports).
ARCHFLAGS ?= -march=native -mclflushopt
CFLAGS   = -Wall -Wextra -O2 $(ARCHFLAGS) $(shell pkg-config --cflags $(PKG)) \
           -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2 -MMD -MP
LDFLAGS  = $(shell pkg-config --libs $(PKG)) -pie -lpthread -lgmp
SRCS     = $(wildcard src/*.c)
OBJS     = $(SRCS:.c=.o)
DEPS     = $(OBJS:.o=.d)
TARGET   = tuxtimings

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

-include $(DEPS)

# Build the tuxbench kernel module (optional — app works without it)
kmod:
	$(MAKE) -C src/tuxbench

kmod-install: kmod
	$(MAKE) -C src/tuxbench install

kmod-clean:
	$(MAKE) -C src/tuxbench clean

# Does not require kernel headers: the module clean is best-effort.
clean:
	rm -f src/*.o src/*.d $(TARGET)
	-@if [ -d /lib/modules/$(shell uname -r)/build ]; then \
		$(MAKE) -C src/tuxbench clean; fi

.PHONY: all clean kmod kmod-install kmod-clean
