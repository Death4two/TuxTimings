obj-m := tuxbench.o
tuxbench-y := tb_main.o tb_avx2.o
# Only the AVX2 helper may use vector registers; everything else must stay
# general-register-only, because kernel code may touch FPU/SIMD state only
# between kernel_fpu_begin() and kernel_fpu_end().
CFLAGS_tb_avx2.o += -mavx2

KVER  ?= $(shell uname -r)
KDIR  ?= /lib/modules/$(KVER)/build
PWD   := $(shell pwd)

KCONFIG := /lib/modules/$(KVER)/build/.config
IS_CLANG := $(shell grep -c "^CONFIG_CC_IS_CLANG=y" $(KCONFIG) 2>/dev/null || echo 0)

ifeq ($(IS_CLANG),1)
    LLVM_FLAG := LLVM=1
else
    LLVM_FLAG :=
endif

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules $(LLVM_FLAG)

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean $(LLVM_FLAG)

install: all
	$(MAKE) -C $(KDIR) M=$(PWD) modules_install $(LLVM_FLAG)
	depmod -A
