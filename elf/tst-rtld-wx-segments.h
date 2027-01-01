/* Helpers to find loaded objects with writable and executable segments.
   Copyright (C) 2026-2027 Free Software Foundation, Inc.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <https://www.gnu.org/licenses/>.  */

#include <link.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* The shared object with a writable and executable segment.  */
#define MODULE "tst-rtld-wx-segments-mod.so"

static bool
has_wx_segment (const struct dl_phdr_info *info)
{
  for (ElfW(Half) i = 0; i < info->dlpi_phnum; i++)
    if (info->dlpi_phdr[i].p_type == PT_LOAD
	&& (info->dlpi_phdr[i].p_flags & (PF_W | PF_X)) == (PF_W | PF_X))
      return true;
  return false;
}

struct wx_objects
{
  /* Number of loaded objects, other than MODULE, with a writable and
     executable segment.  */
  int count;
  /* Whether MODULE is loaded and has a writable and executable segment.  */
  bool module;
};

static int
find_wx_objects_callback (struct dl_phdr_info *info, size_t size,
			  void *closure)
{
  struct wx_objects *objs = closure;

  if (!has_wx_segment (info))
    return 0;

  if (strstr (info->dlpi_name, MODULE) != NULL)
    objs->module = true;
  else
    {
      printf ("info: %s has a writable and executable segment\n",
	      info->dlpi_name[0] != '\0' ? info->dlpi_name : "<main program>");
      objs->count++;
    }

  return 0;
}

/* Find the loaded objects with a writable and executable segment.  Some
   ABIs, such as HPPA and SPARC, place the PLT in such a segment, so every
   object has one there.  */
static struct wx_objects
find_wx_objects (void)
{
  struct wx_objects objs = { 0, false };
  dl_iterate_phdr (find_wx_objects_callback, &objs);
  return objs;
}
