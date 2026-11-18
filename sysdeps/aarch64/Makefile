long-double-fcts = yes

ifeq ($(subdir),elf)
sysdep-dl-routines += \
  dl-bti \
  dl-gcs \
  dl-mte \
  # sysdep-dl-routines

tests += \
  tst-audit26 \
  tst-audit27 \
  # tests

modules-names += \
  tst-audit26mod \
  tst-audit27mod \
  tst-auditmod26 \
  tst-auditmod27 \
  # modules-names

$(objpfx)tst-audit26: $(objpfx)tst-audit26mod.so \
		      $(objpfx)tst-auditmod26.so
LDFLAGS-tst-audit26 += -Wl,-z,lazy
tst-audit26-ENV = LD_AUDIT=$(objpfx)tst-auditmod26.so

$(objpfx)tst-audit27: $(objpfx)tst-audit27mod.so \
		      $(objpfx)tst-auditmod27.so
$(objpfx)tst-audit27mod.so: $(libsupport)
LDFLAGS-tst-audit27 += -Wl,-z,lazy
tst-audit27-ENV = LD_AUDIT=$(objpfx)tst-auditmod27.so

test-srcs += \
  tst-ldd-target-info \
  # test-srcs

ifeq (yes,$(enable-static-pie))
tests-static += \
  tst-ldd-target-info-static \
  # tests-static
endif

$(objpfx)tst-ldd-target-info: $(objpfx)tst-ldd-target-info-none.so
modules-names += tst-ldd-target-info-none

ifeq (yes,$(have-test-bti))
$(objpfx)tst-ldd-target-info: $(objpfx)tst-ldd-target-info-bti.so
modules-names += tst-ldd-target-info-bti
CFLAGS-tst-ldd-target-info.o += -DHAS_BTI
endif

ifeq (yes,$(have-test-pac))
$(objpfx)tst-ldd-target-info: $(objpfx)tst-ldd-target-info-pac.so
modules-names += tst-ldd-target-info-pac
CFLAGS-tst-ldd-target-info.o += -DHAS_PAC
endif

ifeq (yes,$(have-test-gcs))
$(objpfx)tst-ldd-target-info: $(objpfx)tst-ldd-target-info-gcs.so
modules-names += tst-ldd-target-info-gcs
CFLAGS-tst-ldd-target-info.o += -DHAS_GCS
endif

tests-special += $(objpfx)tst-ldd-target-info.out
$(objpfx)tst-ldd-target-info.out: \
	$(addprefix $(..)sysdeps/aarch64/,tst-ldd-target-info.sh tst-ldd-target-info.awk) \
	$(objpfx)tst-ldd-target-info
	AWK=$(AWK) $(SHELL) $< $(objpfx)ld.so '$(test-wrapper-env)' '$(run-program-env)' '$(rpath-link)' \
	  $(objpfx)tst-ldd-target-info \
	  $(..)sysdeps/aarch64/tst-ldd-target-info.awk \
	  '$(have-test-bti)' '$(have-test-pac)' '$(have-test-gcs)' > $@; $(evaluate-test)

ifeq (yes,$(enable-static-pie))
tests-special += $(objpfx)tst-ldd-target-info-static.out
$(objpfx)tst-ldd-target-info-static.out: \
	$(addprefix $(..)sysdeps/aarch64/,tst-ldd-target-info.sh tst-ldd-target-info-static.awk) \
	$(objpfx)tst-ldd-target-info-static
	AWK=$(AWK) $(SHELL) $< $(objpfx)ld.so '$(test-wrapper-env)' '$(run-program-env)' '$(rpath-link)' \
	  $(objpfx)tst-ldd-target-info-static \
	  $(..)sysdeps/aarch64/tst-ldd-target-info-static.awk \
	  '$(have-test-bti)' '$(have-test-pac)' '$(have-test-gcs)' > $@; $(evaluate-test)
endif

endif # elf directory

ifeq ($(subdir),elf)
sysdep-rtld-routines += \
  dl-start \
  # sysdep-rtld-routines
sysdep-dl-routines += \
  dl-tlsdesc \
  tlsdesc \
  # sysdep-dl-routines
gen-as-const-headers += \
  dl-link.sym \
  rtld-global-offsets.sym \
  # gen-as-const-headers

tests-internal += \
  tst-ifunc-arg-1 \
  tst-ifunc-arg-2 \
  tst-ifunc-arg-3 \
  tst-ifunc-arg-4 \
  # tests-internal

CFLAGS-tst-tunables-seal.c += -DTST_SEAL_TUNABLE_NAME=hwcaps
tst-tunables-seal-TUNABLES += glibc.cpu.hwcaps=-midr

tests += \
  tst-vpcs \
  # tests
modules-names += \
  tst-vpcs-mod \
  # modules-names
LDFLAGS-tst-vpcs-mod.so = -Wl,-z,lazy
$(objpfx)tst-vpcs: $(objpfx)tst-vpcs-mod.so
endif

ifeq ($(subdir),csu)
gen-as-const-headers += \
  rtld-global-offsets.sym \
  tlsdesc.sym \
  # gen-as-const-headers
endif

ifeq ($(subdir),gmon)
CFLAGS-mcount.c += -mgeneral-regs-only
endif

ifeq ($(subdir),math)
CPPFLAGS += -I../soft-fp
endif

ifeq ($(subdir),misc)
sysdep_headers += \
  sys/ifunc.h \
  # sysdep_headers
sysdep_routines += \
  __alloc_gcs \
  __arm_za_disable \
  __mte_tag_region \
  __mte_tag_region_zero \
  # sysdep_routines

tests += \
  tst-sme-jmp \
  tst-sme-signal \
  tst-sme-za-state \
  # tests
tests-internal += \
  tst-sme-clone \
  tst-sme-clone3 \
  tst-sme-fork \
  tst-sme-vfork \
  tst-sme-za-disable-fail \
  # tests-internal

$(objpfx)tst-sme-clone3: $(objpfx)clone3.o $(objpfx)__arm_za_disable.o
$(objpfx)tst-sme-za-disable-fail: $(objpfx)__arm_za_disable.o
endif

ifeq ($(subdir),malloc)

endif # malloc directory

ifeq ($(subdir),support)
libsupport-sysdep_routines += \
  support-address-diff \
  support-use-after-free \
  # libsupport-sysdep_routines
endif
