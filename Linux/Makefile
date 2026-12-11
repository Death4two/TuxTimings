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

# Refresh build identity on every invocation, but only touch the header if it changes.
src/build_version.h: FORCE ../VERSION ../scripts/version.sh
	@sh ../scripts/version.sh header > $@.tmp
	@if cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

src/ui.o: src/build_version.h

FORCE:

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

# Unit tests for the pure decoders (no hardware access)
test: tests/test_decode tests/test_spd
	./tests/test_decode
	./tests/test_spd

tests/test_decode: tests/test_decode.c src/dram_decode.c src/util.c src/pm_table.c src/pm_layouts.c
	$(CC) -Wall -Wextra -O1 -o $@ $^ -lm

tests/test_spd: tests/test_spd.c src/spd_decode.c
	$(CC) -Wall -Wextra -O1 -o $@ $^

# Does not require kernel headers: the module clean is best-effort.
clean: clean-app
	-@if [ -d /lib/modules/$(shell uname -r)/build ]; then \
		$(MAKE) -C src/tuxbench clean; fi

clean-app:
	rm -f src/*.o src/*.d src/build_version.h src/build_version.h.tmp $(TARGET) tests/test_decode tests/test_spd

.PHONY: all clean clean-app kmod kmod-install kmod-clean test FORCE
