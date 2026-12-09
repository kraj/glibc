/* Helpers shared by the ldconfig tests that build crafted ELF objects.
   Copyright The GNU Toolchain Authors.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public License as
   published by the Free Software Foundation; either version 2.1 of the
   License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; see the file COPYING.LIB.  If
   not, see <https://www.gnu.org/licenses/>.  */

/* A test builds its object in a zero-filled image with the native Elf32
   and Elf64 structures, so it uses the byte order of the target.  The
   helpers start from the test executable's ELF identification, machine
   and flags, and adjust the class and machine as needed.  */

#ifndef TST_LDCONFIG_ELF_H
#define TST_LDCONFIG_ELF_H

#include <array_length.h>
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xunistd.h>

extern const ElfW(Ehdr) __ehdr_start
  __attribute__ ((visibility ("hidden")));

/* A zero-filled image of an ELF object.  */
struct buf
{
  unsigned char *b;
  size_t n;			/* Bytes written so far.  */
  size_t size;			/* Size of the whole image.  */
};

/* Allocate a zero-filled image of SIZE bytes.  */
static void
buf_alloc (struct buf *t, size_t size)
{
  t->b = xcalloc (1, size);
  t->n = 0;
  t->size = size;
}

/* Append N bytes at the current position.  */
static void
bput (struct buf *t, const void *d, size_t n)
{
  TEST_VERIFY_EXIT (t->n <= t->size && n <= t->size - t->n);
  memcpy (t->b + t->n, d, n);
  t->n += n;
}

static size_t
ehdr_size (int elfclass)
{
  return elfclass == ELFCLASS64 ? sizeof (Elf64_Ehdr) : sizeof (Elf32_Ehdr);
}

static size_t
phdr_size (int elfclass)
{
  return elfclass == ELFCLASS64 ? sizeof (Elf64_Phdr) : sizeof (Elf32_Phdr);
}

static size_t
dyn_size (int elfclass)
{
  return elfclass == ELFCLASS64 ? sizeof (Elf64_Dyn) : sizeof (Elf32_Dyn);
}

/* The size of an address-sized field of an object of the class.  */
static size_t
addr_size (int elfclass)
{
  return elfclass == ELFCLASS64 ? 8 : 4;
}

/* Fill *OUT (large enough for both classes) with an ELF header for a
   shared object of the class and return its size.  A zero PHENTSIZE
   selects the size of the class's Phdr.  */
static size_t
make_ehdr (int elfclass, uint16_t phnum, uint64_t phoff, uint16_t phentsize,
	   Elf64_Ehdr *out)
{
  uint16_t machine = __ehdr_start.e_machine;

  /* The i386 ldconfig only accepts ELFCLASS64 objects for x86-64.  */
  if (elfclass == ELFCLASS64 && machine == EM_386)
    machine = EM_X86_64;

  if (elfclass == ELFCLASS64)
    {
      memset (out, 0, sizeof *out);
      memcpy (out->e_ident, __ehdr_start.e_ident, EI_NIDENT);
      out->e_ident[EI_CLASS] = ELFCLASS64;
      out->e_type = ET_DYN;
      out->e_machine = machine;
      out->e_version = EV_CURRENT;
      out->e_phoff = phoff;
      out->e_ehsize = sizeof *out;
      out->e_phentsize = phentsize != 0 ? phentsize : sizeof (Elf64_Phdr);
      out->e_phnum = phnum;
      out->e_flags = __ehdr_start.e_flags;
      return sizeof *out;
    }
  else
    {
      Elf32_Ehdr e;
      memset (&e, 0, sizeof e);
      memcpy (&e.e_ident, __ehdr_start.e_ident, EI_NIDENT);
      e.e_ident[EI_CLASS] = ELFCLASS32;
      e.e_type = ET_DYN;
      e.e_machine = machine;
      e.e_version = EV_CURRENT;
      e.e_phoff = phoff;
      e.e_ehsize = sizeof e;
      e.e_phentsize = phentsize != 0 ? phentsize : sizeof (Elf32_Phdr);
      e.e_phnum = phnum;
      e.e_flags = __ehdr_start.e_flags;
      memcpy (out, &e, sizeof e);
      return sizeof e;
    }
}

/* Write the ELF header at offset POS.  */
static void
put_ehdr (struct buf *t, size_t pos, int elfclass, uint16_t phnum,
	  uint64_t phoff, uint16_t phentsize)
{
  Elf64_Ehdr e;
  size_t n = make_ehdr (elfclass, phnum, phoff, phentsize, &e);
  t->n = pos;
  bput (t, &e, n);
}

/* Write a program header at offset POS.  */
static void
put_phdr (struct buf *t, size_t pos, int elfclass, uint32_t type,
	  uint64_t p_offset, uint64_t p_vaddr, uint64_t p_filesz,
	  uint64_t p_align)
{
  if (elfclass == ELFCLASS64)
    {
      Elf64_Phdr p;
      memset (&p, 0, sizeof p);
      p.p_type = type;
      p.p_flags = PF_R;
      p.p_offset = p_offset;
      p.p_vaddr = p_vaddr;
      p.p_paddr = p_vaddr;
      p.p_filesz = p_filesz;
      p.p_memsz = p_filesz;
      p.p_align = p_align;
      t->n = pos;
      bput (t, &p, sizeof p);
    }
  else
    {
      Elf32_Phdr p;
      memset (&p, 0, sizeof p);
      p.p_type = type;
      p.p_offset = p_offset;
      p.p_vaddr = p_vaddr;
      p.p_paddr = p_vaddr;
      p.p_filesz = p_filesz;
      p.p_memsz = p_filesz;
      p.p_align = p_align;
      t->n = pos;
      bput (t, &p, sizeof p);
    }
}

/* Write a dynamic entry at offset POS.  */
static void
put_dyn (struct buf *t, size_t pos, int elfclass, int64_t tag, uint64_t val)
{
  if (elfclass == ELFCLASS64)
    {
      Elf64_Dyn d;
      memset (&d, 0, sizeof d);
      d.d_tag = tag;
      d.d_un.d_val = val;
      t->n = pos;
      bput (t, &d, sizeof d);
    }
  else
    {
      Elf32_Dyn d;
      memset (&d, 0, sizeof d);
      d.d_tag = tag;
      d.d_un.d_val = val;
      t->n = pos;
      bput (t, &d, sizeof d);
    }
}

static void
execv_wrapper (void *args)
{
  char **argv = args;

  execv (argv[0], argv);
  FAIL_EXIT1 ("execv: %m");
}

/* Write the first LEN bytes of the image to the new file PATH.  */
static void
write_object (const char *path, const struct buf *t, size_t len)
{
  TEST_VERIFY_EXIT (len <= t->size);

  int fd = xopen (path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  xwrite (fd, t->b, len);
  xclose (fd);
}

/* Run the ldconfig of the test container in a subprocess with the
   NULL-terminated arguments TAIL following the program name and return
   the captured result; the caller frees it with
   support_capture_subprocess_free.  */
static struct support_capture_subprocess
run_ldconfig (char *const *tail)
{
  char *argv[16];
  size_t n = 1;

  argv[0] = xasprintf ("%s/ldconfig", support_install_rootsbindir);
  for (size_t i = 0; tail[i] != NULL; ++i)
    {
      TEST_VERIFY_EXIT (n < array_length (argv) - 1);
      argv[n++] = tail[i];
    }
  argv[n] = NULL;
  struct support_capture_subprocess result
    = support_capture_subprocess (execv_wrapper, argv);
  free (argv[0]);
  return result;
}

#endif /* TST_LDCONFIG_ELF_H */
