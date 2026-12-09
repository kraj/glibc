/* Test ldconfig with malformed ELF objects (bug 35049).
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

/* Each test case places a crafted ELF object in its own directory and
   runs "ldconfig -v -i -n <dir>" on it in a subprocess.  ldconfig must
   exit with status 0.  An object that ldconfig accepts gets a symbolic
   link named after its DT_SONAME; a malformed object is ignored, and
   the table below says which diagnostic ldconfig reports for it.

   The malformed objects only contain inconsistent header fields; they
   never allocate the sizes they claim.  Except for the truncated ELF
   headers, they are padded to a multiple of the page size, so that a
   read past the end of the file also leaves the mapping of a real file.

   The objects are built with the helpers of tst-ldconfig-elf.h, which
   are shared with tst-ldconfig-bad-note.c.  Most cases are built in
   both ELF classes; where the dispatcher does not handle the other
   class or machine, ldconfig skips the file, the test reports that and
   only checks that no link is created.  */

#include <dirent.h>
#include <elf.h>
#include <link.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <array_length.h>
#include <support/capture_subprocess.h>
#include <support/check.h>
#include <support/support.h>
#include <support/xunistd.h>

#include "tst-ldconfig-elf.h"

/* Round SIZE up to a multiple of the page size.  */
static size_t
page_align (size_t size)
{
  size_t ps = sysconf (_SC_PAGESIZE);
  return (size + ps - 1) & -ps;
}

/* The size of an image that needs at least MIN bytes: FILE_SIZE when it
   is larger, else MIN.  A zero FILE_SIZE asks for the smallest image.  */
static size_t
fit_size (size_t min, size_t file_size)
{
  return file_size > min ? file_size : min;
}

/* String table of the default object; the soname is at offset 1.  */
static const char strtab[] = "\0libtstelf.so.1";

/* Build the default object:  Elf header, a PT_LOAD covering the whole
   file if LOAD is nonzero, PT_DYNAMIC with DT_STRTAB, DT_SONAME and
   DT_NULL, and the string table.  PT_DYNAMIC is exactly as large as the
   dynamic table.  Return the offset of the dynamic table.  */
static size_t
build_object (struct buf *t, int elfclass, size_t file_size, int load)
{
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t dyn_off = E + (1 + load) * P;
  size_t strtab_off = dyn_off + 3 * D;
  size_t size = fit_size (strtab_off + sizeof strtab, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 1 + load, E, 0);
  if (load)
    put_phdr (t, E, elfclass, PT_LOAD, 0, 0, size, 0x1000);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off, 3 * D,
	    0x1000);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, strtab_off);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, 1);
  put_dyn (t, dyn_off + 2 * D, elfclass, DT_NULL, 0);
  t->n = strtab_off;
  bput (t, strtab, sizeof strtab);
  return dyn_off;
}

static void
build_legit (struct buf *t, int elfclass, size_t file_size)
{
  build_object (t, elfclass, file_size, 1);
}

/* No PT_LOAD covers the string table: its virtual address is used as the
   file offset.  */
static void
build_no_load (struct buf *t, int elfclass, size_t file_size)
{
  build_object (t, elfclass, file_size, 0);
}

/* PT_LOAD maps the file at virtual address 0x1000, so the address of the
   string table differs from its file offset.  */
static void
build_load_vaddr_off (struct buf *t, int elfclass, size_t file_size)
{
  size_t D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  size_t strtab_off = dyn_off + 3 * D;
  put_phdr (t, ehdr_size (elfclass), elfclass, PT_LOAD, 0, 0x1000, t->size,
	    0x1000);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, 0x1000 + strtab_off);
}

/* The PT_LOAD with the string table is stored at file offset 0x1000 but
   mapped at address 0 (p_vaddr < p_offset).  */
static void
build_load_vaddr_lt_off (struct buf *t, int elfclass, size_t file_size)
{
  const uint64_t gap = 0x1000;
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t dyn_off = gap + E + 2 * P;
  size_t strtab_off = dyn_off + 3 * D;
  size_t size = fit_size (strtab_off + sizeof strtab, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 2, E, 0);
  put_phdr (t, E, elfclass, PT_LOAD, gap, 0, size - gap, 0x1000);
  put_phdr (t, E + P, elfclass, PT_DYNAMIC, dyn_off, dyn_off - gap, 3 * D,
	    0x1000);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, strtab_off - gap);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, 1);
  put_dyn (t, dyn_off + 2 * D, elfclass, DT_NULL, 0);
  t->n = strtab_off;
  bput (t, strtab, sizeof strtab);
}

/* PT_DYNAMIC ends after DT_SONAME: the table has no DT_NULL, the string
   table follows right after it.  */
static void
build_dyn_no_null (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass), D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off, 2 * D,
	    0x1000);
}

/* PT_DYNAMIC ends in the middle of the entry after the DT_NULL.  The
   partial entry is the beginning of the string table, which is not all
   zero.  */
static void
build_dyn_partial_tail (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass), D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off,
	    3 * D + addr_size (elfclass), 0x1000);
}

/* No DT_SONAME: ldconfig uses the file name and creates no link.  */
static void
build_no_soname (struct buf *t, int elfclass, size_t file_size)
{
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_dyn (t, dyn_off + dyn_size (elfclass), elfclass, DT_NULL, 0);
}

/* The string table ends at the end of the file: the NUL of the soname is
   the last byte of the file.  */
static void
build_soname_nul_last (struct buf *t, int elfclass, size_t file_size)
{
  /* sizeof name counts the NUL, which is the last byte of the file.  */
  static const char name[] = "libtstelf-last.so";
  size_t D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  t->n = t->size - sizeof name;
  bput (t, name, sizeof name);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, t->size - sizeof name);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, 0);
}

/* The program header table starts in the file, but the last entry ends
   past the end of the file, before its p_filesz.  */
static void
build_phdr_table_past_eof (struct buf *t, int elfclass, size_t file_size)
{
  uint32_t type = PT_DYNAMIC;	/* p_type is 4 bytes in both classes.  */
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  /* Half an entry of the class:  up to p_paddr.  */
  size_t half = 4 * addr_size (elfclass);
  size_t size = fit_size (E + 2 * P + half, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 3, size - 2 * P - half, 0);
  t->n = size - half;
  bput (t, &type, sizeof type);
}

/* The program header table is far outside the file.  */
static void
build_phoff_huge (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass);
  build_object (t, elfclass, file_size, 1);
  put_ehdr (t, 0, elfclass, 2,
	    elfclass == ELFCLASS64 ? E + (1ULL << 32) : 0x80000000, 0);
}

/* e_phentsize differs from sizeof (Phdr), which the dynamic linker
   rejects as well.  */
static void
build_phentsize (struct buf *t, int elfclass, size_t file_size)
{
  build_object (t, elfclass, file_size, 1);
  put_ehdr (t, 0, elfclass, 2, ehdr_size (elfclass),
	    phdr_size (elfclass) + 8);
}

/* The dynamic table ends at the end of the file with neither DT_NULL nor
   DT_STRTAB:  the search for the string table reads past the file.  */
static void
build_dyn_strtab_past_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t size = fit_size (E + P + 2 * D, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 1, E, 0);
  put_phdr (t, E, elfclass, PT_DYNAMIC, size - 2 * D, 0, 2 * D, 0x1000);
  put_dyn (t, size - 2 * D, elfclass, DT_NEEDED, 1);
  put_dyn (t, size - D, elfclass, DT_NEEDED, 2);
}

/* Like the previous object, but the file goes on:  DT_STRTAB, DT_SONAME
   and DT_NULL follow after the end that PT_DYNAMIC declares.  */
static void
build_dyn_strtab_after_seg (struct buf *t, int elfclass, size_t file_size)
{
  static const char after[] = "\0libtstelf-after-seg.so";
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t dyn_off = E + P;
  size_t strtab_off = dyn_off + 5 * D;
  size_t size = fit_size (strtab_off + sizeof after, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 1, E, 0);
  put_phdr (t, E, elfclass, PT_DYNAMIC, dyn_off, 0, 2 * D, 0x1000);
  put_dyn (t, dyn_off, elfclass, DT_NEEDED, 1);
  put_dyn (t, dyn_off + D, elfclass, DT_NEEDED, 2);
  /* Past the segment.  */
  put_dyn (t, dyn_off + 2 * D, elfclass, DT_STRTAB, strtab_off);
  put_dyn (t, dyn_off + 3 * D, elfclass, DT_SONAME, 1);
  put_dyn (t, dyn_off + 4 * D, elfclass, DT_NULL, 0);
  t->n = strtab_off;
  bput (t, after, sizeof after);
}

/* DT_STRTAB is found, but the dynamic table ends at the end of the file
   with neither DT_NULL nor DT_SONAME:  the search for the soname reads
   past the file.  */
static void
build_dyn_soname_past_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t size = fit_size (E + P + 3 * D + sizeof strtab, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 1, E, 0);
  put_phdr (t, E, elfclass, PT_DYNAMIC, size - 2 * D, 0, 2 * D, 0x1000);
  bput (t, strtab, sizeof strtab);
  put_dyn (t, size - 2 * D, elfclass, DT_STRTAB, E + P);
  put_dyn (t, size - D, elfclass, DT_NEEDED, 1);
}

/* PT_DYNAMIC only covers DT_STRTAB; DT_SONAME and DT_NULL come after the
   end of the segment.  */
static void
build_dyn_soname_after_seg (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass), D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off, D,
	    0x1000);
}

/* PT_DYNAMIC ends in the middle of the DT_SONAME entry, which follows
   DT_STRTAB and DT_NEEDED.  */
static void
build_dyn_partial_entry (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass), D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off,
	    2 * D + addr_size (elfclass), 0x1000);
  put_dyn (t, dyn_off + D, elfclass, DT_NEEDED, 1);
  put_dyn (t, dyn_off + 2 * D, elfclass, DT_SONAME, 1);
}

/* PT_DYNAMIC starts at the end of the file.  */
static void
build_dyn_off_at_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t size = fit_size (E + P, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 1, E, 0);
  put_phdr (t, E, elfclass, PT_DYNAMIC, size, 0, dyn_size (elfclass),
	    0x1000);
}

/* PT_DYNAMIC is far outside the file.  */
static void
build_dyn_off_huge (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass), D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC,
	    dyn_off + (elfclass == ELFCLASS64 ? 1ULL << 32 : 0x80000000ull),
	    0, 3 * D, 0x1000);
}

/* PT_DYNAMIC claims a table far larger than the file.  */
static void
build_dyn_filesz_huge (struct buf *t, int elfclass, size_t file_size)
{
  size_t P = phdr_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, dyn_off - P, elfclass, PT_DYNAMIC, dyn_off, dyn_off,
	    elfclass == ELFCLASS64 ? 1ULL << 32 : 0xfffff000, 0x1000);
}

/* DT_STRTAB points past the end of the file.  */
static void
build_strtab_past_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t dyn_off = build_object (t, elfclass, file_size, 0);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, t->size + 0x1000);
}

/* DT_STRTAB falls into a PT_LOAD that starts near the end of the file
   and is much larger than the file:  the file offset computed from it
   is past the end of the file.  */
static void
build_strtab_load_past_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_phdr (t, E, elfclass, PT_LOAD, t->size - 16, 0, 0x10000, 0x1000);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, 0x100);
}

/* DT_STRTAB is a huge value whose low bits are the offset of the string
   table.  On a 32-bit host the pointer arithmetic wraps around.  */
static void
build_strtab_overflow (struct buf *t, int elfclass, size_t file_size)
{
  size_t D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 0);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB,
	   dyn_off + 3 * D
	   + (elfclass == ELFCLASS64 ? 1ULL << 32 : 0x80000000ull));
}

/* The string table starts at the end of the file.  */
static void
build_soname_at_eof (struct buf *t, int elfclass, size_t file_size)
{
  size_t D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, t->size);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, 0);
}

/* The soname runs up to the end of the file without a NUL.  */
static void
build_soname_no_nul (struct buf *t, int elfclass, size_t file_size)
{
  size_t D = dyn_size (elfclass);
  size_t dyn_off = build_object (t, elfclass, file_size, 1);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, t->size - 16);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, 0);
  t->n = t->size - 16;
  memset (t->b + t->n, 'A', 16);
}

/* DT_SONAME is -1:  added to the string table offset it points one byte
   before the string table, the X of the filler in front of it.  */
static void
build_soname_overflow (struct buf *t, int elfclass, size_t file_size)
{
  size_t E = ehdr_size (elfclass), P = phdr_size (elfclass);
  size_t D = dyn_size (elfclass);
  size_t dyn_off = E + 2 * P;
  size_t strtab_off = dyn_off + 3 * D + 8;
  size_t size = fit_size (strtab_off + sizeof strtab, file_size);

  buf_alloc (t, size);
  put_ehdr (t, 0, elfclass, 2, E, 0);
  put_phdr (t, E, elfclass, PT_LOAD, 0, 0, size, 0x1000);
  put_phdr (t, E + P, elfclass, PT_DYNAMIC, dyn_off, dyn_off, 3 * D,
	    0x1000);
  put_dyn (t, dyn_off, elfclass, DT_STRTAB, strtab_off);
  put_dyn (t, dyn_off + D, elfclass, DT_SONAME, -1);
  put_dyn (t, dyn_off + 2 * D, elfclass, DT_NULL, 0);
  t->n = strtab_off - 8;
  bput (t, "\0\0\0\0\0\0\0X", 8);
  bput (t, strtab, sizeof strtab);
}

/* The first FILE_SIZE bytes of an ELFCLASS64 header, FILE_SIZE being
   smaller than sizeof (Elf64_Ehdr).  */
static void
build_short_e64 (struct buf *t, int elfclass, size_t file_size)
{
  Elf64_Ehdr e;
  make_ehdr (elfclass, 0, 0, 0, &e);
  buf_alloc (t, file_size);
  bput (t, &e, file_size);
}

/* Diagnostics of ldconfig that the cases refer to.  */
#define TRUNCATED	"is truncated"
#define PHENTSIZE	"program header entry size"

/* One test case.  The object is built in both ELF classes, unless
   CLASS64_ONLY is set.  FILE_SIZE is the exact size of the file; zero
   selects the smallest image that holds the object, padded to the page
   size.  SONAME is the link ldconfig must create, NULL for none.  DIAG
   is a diagnostic ldconfig must print, NULL for none.  */
struct test_case
{
  const char *name;
  void (*build) (struct buf *t, int elfclass, size_t file_size);
  size_t file_size;
  const char *soname;
  const char *diag;
  bool class64_only;
};

/* An object that ldconfig accepts: it must create the link SONAME.  */
#define WELL_FORMED(Name, Build, Soname) \
  { Name, Build, 0, Soname, NULL, false }

/* A malformed object: ldconfig must ignore it and print DIAG.  */
#define MALFORMED(Name, Build, Diag) \
  { Name, Build, 0, NULL, Diag, false }

static const struct test_case tests[] =
{
  /* Objects that ldconfig accepts.  */
  WELL_FORMED ("legit", build_legit, "libtstelf.so.1"),
  WELL_FORMED ("load-vaddr-off", build_load_vaddr_off, "libtstelf.so.1"),
  WELL_FORMED ("load-vaddr-lt-off", build_load_vaddr_lt_off,
	       "libtstelf.so.1"),
  WELL_FORMED ("no-load", build_no_load, "libtstelf.so.1"),
  WELL_FORMED ("dyn-no-null", build_dyn_no_null, "libtstelf.so.1"),
  WELL_FORMED ("dyn-partial-tail", build_dyn_partial_tail, "libtstelf.so.1"),
  WELL_FORMED ("soname-nul-last", build_soname_nul_last, "libtstelf-last.so"),
  WELL_FORMED ("no-soname", build_no_soname, NULL),

  /* Program header table.  */
  MALFORMED ("phdr-table-past-eof", build_phdr_table_past_eof, TRUNCATED),
  MALFORMED ("phoff-huge", build_phoff_huge, TRUNCATED),
  MALFORMED ("phentsize", build_phentsize, PHENTSIZE),

  /* Dynamic segment.  */
  MALFORMED ("dyn-strtab-past-eof", build_dyn_strtab_past_eof, NULL),
  MALFORMED ("dyn-strtab-after-seg", build_dyn_strtab_after_seg, NULL),
  MALFORMED ("dyn-soname-past-eof", build_dyn_soname_past_eof, NULL),
  MALFORMED ("dyn-soname-after-seg", build_dyn_soname_after_seg, NULL),
  MALFORMED ("dyn-partial-entry", build_dyn_partial_entry, NULL),
  MALFORMED ("dyn-off-at-eof", build_dyn_off_at_eof, TRUNCATED),
  MALFORMED ("dyn-off-huge", build_dyn_off_huge, TRUNCATED),
  MALFORMED ("dyn-filesz-huge", build_dyn_filesz_huge, TRUNCATED),

  /* String table and soname.  */
  MALFORMED ("strtab-past-eof", build_strtab_past_eof, TRUNCATED),
  MALFORMED ("strtab-load-past-eof", build_strtab_load_past_eof, TRUNCATED),
  MALFORMED ("strtab-overflow", build_strtab_overflow, TRUNCATED),
  MALFORMED ("soname-at-eof", build_soname_at_eof, TRUNCATED),
  MALFORMED ("soname-no-nul", build_soname_no_nul, TRUNCATED),
  MALFORMED ("soname-overflow", build_soname_overflow, TRUNCATED),

  /* Truncated ELF64 headers, in the ELFCLASS64 object only.  */
  { "short-e64-52", build_short_e64, 52, NULL, TRUNCATED, true },
  { "short-e64-57", build_short_e64, 57, NULL, TRUNCATED, true },
  { "short-e64-58", build_short_e64, 58, NULL, TRUNCATED, true },
  { "short-e64-63", build_short_e64, 63, NULL, TRUNCATED, true },
};

/* Diagnostics of objects that the target does not handle:  ldconfig
   then ignores the file before it parses it.  */
static bool
skipped_by_target (const char *err)
{
  return strstr (err, "is for unknown machine") != NULL
    || strstr (err, "is a 32 bit ELF file") != NULL
    || strstr (err, "is a 64 bit ELF file") != NULL;
}

/* The directory must hold the object and, if SONAME is not NULL, a link
   SONAME pointing to it; nothing else.  */
static void
check_dir (const char *name, const char *dir, const char *soname)
{
  DIR *d = opendir (dir);
  TEST_VERIFY_EXIT (d != NULL);

  int objects = 0, links = 0;
  struct dirent *e;
  while ((e = readdir (d)) != NULL)
    {
      if (strcmp (e->d_name, ".") == 0 || strcmp (e->d_name, "..") == 0)
	continue;
      if (strcmp (e->d_name, "libbadelf.so") == 0)
	objects++;
      else if (soname != NULL && strcmp (e->d_name, soname) == 0)
	{
	  char target[32];
	  ssize_t n = readlinkat (dirfd (d), soname, target, sizeof target);
	  TEST_VERIFY_EXIT (n >= 0 && n < sizeof target);
	  target[n] = '\0';
	  if (strcmp (target, "libbadelf.so") != 0)
	    FAIL ("%s: link %s points to %s", name, soname, target);
	  links++;
	}
      else
	FAIL ("%s: unexpected directory entry %s", name, e->d_name);
    }
  closedir (d);

  if (objects != 1)
    FAIL ("%s: expected the object in %s, found %d", name, dir, objects);
  if (links != (soname != NULL))
    FAIL ("%s: expected %s link in %s, found %d", name,
	  soname != NULL ? "a" : "no", dir, links);
}

/* Run one test case:  write the object of the class into its own
   directory, run ldconfig on it and check the exit status, the
   diagnostic and the directory.  */
static void
run_case (const struct test_case *tc, int elfclass)
{
  char *name = xasprintf ("%s-%s", tc->name,
			  elfclass == ELFCLASS64 ? "64" : "32");

  struct buf t;
  size_t size = tc->file_size;
  if (size == 0)
    {
      /* Build once to learn the smallest size that holds the object.  */
      tc->build (&t, elfclass, 0);
      size = page_align (t.size);
      free (t.b);
    }
  tc->build (&t, elfclass, size);

  char *dir = xasprintf ("/tst-ldconfig-bad-elf-%s", name);
  xmkdirp (dir, 0777);
  char *path = xasprintf ("%s/libbadelf.so", dir);
  write_object (path, &t, t.size);
  free (t.b);
  free (path);

  char *tail[] =
    { (char *) "-v", (char *) "-i", (char *) "-n", dir, NULL };
  struct support_capture_subprocess result = run_ldconfig (tail);
  support_capture_subprocess_check (&result, name, 0,
				    sc_allow_stdout | sc_allow_stderr);

  const char *soname = tc->soname;
  const char *diag = tc->diag;
  if (skipped_by_target (result.err.buffer))
    {
      printf ("info: %s: not handled by this target\n", name);
      soname = NULL;
      diag = NULL;
    }
  else if (tc->file_size != 0
	   && strstr (result.err.buffer, "too small, not checked") != NULL)
    {
      /* Files shorter than the native ELF header are rejected before
	 process_elf_file sees them.  */
      printf ("info: %s: too small for this target\n", name);
      diag = NULL;
    }

  if (diag != NULL && strstr (result.err.buffer, diag) == NULL)
    FAIL ("%s: expected the diagnostic \"%s\"", name, diag);
  check_dir (name, dir, soname);

  support_capture_subprocess_free (&result);
  free (dir);
  free (name);
}

static int
do_test (void)
{
  int native = sizeof (ElfW (Addr)) == 8 ? ELFCLASS64 : ELFCLASS32;
  int other = native == ELFCLASS64 ? ELFCLASS32 : ELFCLASS64;

  for (size_t i = 0; i < array_length (tests); i++)
    {
      run_case (&tests[i], tests[i].class64_only ? ELFCLASS64 : native);
      if (!tests[i].class64_only)
	run_case (&tests[i], other);
    }
  return 0;
}

#include <support/test-driver.c>
