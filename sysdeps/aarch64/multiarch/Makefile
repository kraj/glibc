ifeq ($(subdir),string)
sysdep_routines += \
  memchr_generic \
  memchr_sve2 \
  memcmp_generic \
  memcmp_kunpeng950 \
  memcmp_sve \
  memcpy_a64fx \
  memcpy_generic \
  memcpy_kunpeng950 \
  memcpy_mops \
  memcpy_oryon1 \
  memcpy_sve \
  memmove_mops \
  memset_a64fx \
  memset_generic \
  memset_kunpeng \
  memset_mops \
  memset_oryon1 \
  memset_sve_zva64 \
  memset_zva64 \
  strchr_generic \
  strchr_sve2 \
  strchrnul_generic \
  strchrnul_sve2 \
  strcmp_generic \
  strcmp_sve \
  strlen_asimd \
  strlen_generic \
  strlen_sve2 \
  # sysdep_routines
endif # ifeq ($(subdir),string)

ifeq ($(subdir),malloc)
sysdep_routines += \
  malloc-ifuncs \
  malloc-mte \
  # sysdep_routines
endif # ifeq ($(subdir),malloc)
