ifeq ($(subdir),misc)
sysdep_headers += \
  sys/asm.h \
  # sysdep_headers

tests += \
  tst-hwcap-tunables \
  # tests

tst-hwcap-tunables-ARGS = -- $(host-test-program-cmd)
endif

ifeq ($(subdir),math)
tests += \
  tst-narrow-inexact \
  # tests

CFLAGS-tst-narrow-inexact.c += -fno-builtin
endif

ifeq ($(subdir),elf)
sysdep-dl-routines += \
  dl-tlsdesc \
  tlsdesc \
  # sysdep-dl-routines

gen-as-const-headers += \
  dl-link.sym \
  # gen-as-const-headers

tests += \
  tst-audit29 \
  # tests

modules-names += \
  tst-audit29mod \
  tst-auditmod29 \
  # modules-names

$(objpfx)tst-audit29: $(objpfx)tst-audit29mod.so $(objpfx)tst-auditmod29.so
$(objpfx)tst-audit29mod.so: $(libsupport)
LDFLAGS-tst-audit29 += -Wl,-z,lazy
tst-audit29-ENV = LD_AUDIT=$(objpfx)tst-auditmod29.so

ifeq (yes,$(have-test-loongarch-other-abi))
tests += tst-dlopen-other-abi

abi-modules-names = \
  tst-dlopen-abi-mod-other \
  tst-dlopen-abi-mod-same \
  # abi-modules-names

CFLAGS-tst-dlopen-abi-mod-other.c += \
  -mabi=$(loongarch-other-abi) $(no-stack-protector)
CFLAGS-tst-dlopen-abi-mod-same.c += $(no-stack-protector)

modules-names += $(abi-modules-names)
modules-names-nobuild += $(abi-modules-names)

# The generic module rule would link the default-ABI abi-note.o and libc,
# which fails for modules built with the other ABI.  Link these modules
# directly and the linker determines the ABI from their objects.
$(objpfx)tst-dlopen-abi-mod-%.so: $(objpfx)tst-dlopen-abi-mod-%.os
	$(LINK.o) -shared -nostdlib -Wl,-z,defs -o $@ $<

$(objpfx)tst-dlopen-other-abi.out: \
  $(objpfx)tst-dlopen-abi-mod-other.so \
  $(objpfx)tst-dlopen-abi-mod-same.so
endif

CFLAGS-tst-tunables-seal.c += -DTST_SEAL_TUNABLE_NAME=hwcaps
tst-tunables-seal-TUNABLES += glibc.cpu.hwcaps=-LASX
endif

ifeq ($(subdir),csu)
gen-as-const-headers += \
  tlsdesc.sym \
  # gen-as-const-headers
endif

ifeq ($(subdir),elf)
sysdep-dl-routines += \
  dl-get-cpu-features \
  # sysdep-dl-routines

# Disable the compiler from using LSX for TLS descriptor tests, or storing into
# 16B TLS variable may clobber FP/vector registers and prevent us from checking
# their contents.
ifeq (yes,$(loongarch-vec-com))
CFLAGS-tst-gnu2-tls2mod0.c += -mno-lsx
CFLAGS-tst-gnu2-tls2mod1.c += -mno-lsx
CFLAGS-tst-gnu2-tls2mod2.c += -mno-lsx
endif
endif

ifeq ($(subdir),setjmp)
ifeq ($(with-fp),yes)
tests += tst-setjmp-fs-regs
extra-test-objs += tst-setjmp-fs-helper.o

$(objpfx)tst-setjmp-fs-regs: $(objpfx)tst-setjmp-fs-helper.o

# The generated offset describes __fpregs, which exists only in the
# hard-float jmp_buf.  with-fp is the result of configure testing
# !defined __loongarch_soft_float, the assembly sources use the same condition
# to guard this include.
gen-as-const-headers += jmpbuf-fp-offset.sym
endif
endif

# LoongArch's assembler also needs to know about PIC as it changes the
# definition of some assembler macros.
ASFLAGS-.os += \
  $(pic-ccflag) \
  # ASFLAGS-.os

# All the objects in lib*_nonshared.a need to be compiled with medium code
# model or large applications may fail to link.
ifeq (yes,$(have-cmodel-medium))
CFLAGS-.oS += \
  -mcmodel=medium \
  # CFLAGS-.oS
endif
