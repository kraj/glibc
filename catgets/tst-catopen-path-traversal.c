/* Test that catopen rejects locale values with path traversal (bug 35137).
   Copyright The GNU Toolchain Authors.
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

#include <locale.h>
#include <nl_types.h>
#include <stdlib.h>
#include <support/check.h>
#include <support/support.h>
#include <support/temp_file.h>
#include <support/xunistd.h>

static void
check_rejected (const char *nlspath, const char *lang, const char *cat_name,
		int flag)
{
  TEST_COMPARE (setenv ("NLSPATH", nlspath, 1), 0);
  if (lang != NULL)
    TEST_COMPARE (setenv ("LANG", lang, 1), 0);

  nl_catd cd = catopen (cat_name, flag);
  TEST_VERIFY (cd == (nl_catd) -1);
  if (cd != (nl_catd) -1)
    TEST_COMPARE (catclose (cd), 0);
}

static void
check_message (const char *nlspath, const char *lang, const char *cat_name)
{
  TEST_COMPARE (setenv ("NLSPATH", nlspath, 1), 0);
  TEST_COMPARE (setenv ("LANG", lang, 1), 0);

  nl_catd cd = catopen (cat_name, 0);
  TEST_VERIFY_EXIT (cd != (nl_catd) -1);
  TEST_COMPARE_STRING (catgets (cd, 42, 1, "fallback"),
		       "Explicitly assigned #2");
  TEST_COMPARE (catclose (cd), 0);
}

static int
do_test (void)
{
  char *objpfx = xasprintf ("%s/catgets", support_objdir_root);
  char *nlspath_L = xasprintf ("%s/%%L/%%N.cat", objpfx);
  char *nlspath_l = xasprintf ("%s/%%l/%%N.cat", objpfx);
  char *nlspath_de_L = xasprintf ("%s/de/%%L/%%N.cat", objpfx);
  char *nlspath_de_c = xasprintf ("%s/de/%%c/%%N.cat", objpfx);
  char *abs_de = xasprintf ("%s/de", objpfx);
  char *test2_cat = xasprintf ("%s/test2.cat", objpfx);

  /* Verify that a legitimate LANG value loads the expected catalog.  */
  TEST_COMPARE (setenv ("NLSPATH", nlspath_L, 1), 0);
  TEST_COMPARE (setenv ("LANG", "de", 1), 0);
  nl_catd cd = catopen ("libc", 0);
  TEST_VERIFY_EXIT (cd != (nl_catd) -1);
  TEST_COMPARE (catclose (cd), 0);

  /* A bare ".." in LANG must be rejected.  Without the fix this resolves
     to <objpfx>/de/../test2.cat, which is an existing catalog.  */
  check_rejected (nlspath_de_L, "..", "test2", 0);

  /* A relative path leaving and re-entering the catalog directory must
     be rejected.  Without the fix this resolves to
     <objpfx>/de/../de/libc.cat.  */
  check_rejected (nlspath_de_L, "../de", "libc", 0);

  /* Multiple levels of directory traversal must be rejected.  Without
     the fix this resolves to <objpfx>/de/../../catgets/de/libc.cat.  */
  check_rejected (nlspath_de_L, "../../catgets/de", "libc", 0);

  /* A path containing "/.." must be rejected.  Without the fix this
     resolves to <objpfx>/de/../test2.cat.  */
  check_rejected (nlspath_L, "de/..", "test2", 0);

  /* Any path separator in LANG must be rejected even without "..".
     Without the fix this resolves to <objpfx>/./de/libc.cat.  */
  check_rejected (nlspath_L, "./de", "libc", 0);

  /* An absolute path in LANG must be rejected when NLSPATH starts with %L.
     Without the fix this resolves to <objpfx>/de/libc.cat.  */
  check_rejected ("%L/%N.cat", abs_de, "libc", 0);

  /* A codeset equal to ".." must also be rejected so %c cannot traverse
     into the parent directory.  Without the fix this resolves to
     <objpfx>/de/../test2.cat.  */
  check_rejected (nlspath_de_c, "de...", "test2", 0);
  check_rejected (nlspath_de_c, "....", "test2", 0);

  /* Verify that rejected LANG values fall back to the "C" locale rather
     than using the untrusted value.  */
  char *tmpdir = support_create_temp_directory ("tst-catopen-path-traversal-");
  char *cdir = xasprintf ("%s/C", tmpdir);
  xmkdir (cdir, 0777);
  add_temp_file (cdir);
  char *ccat = xasprintf ("%s/test2.cat", cdir);
  xsymlink (test2_cat, ccat);
  add_temp_file (ccat);
  char *nlspath_tmp = xasprintf ("%s/%%L/%%N.cat", tmpdir);

  /* Verify that valid language, territory, and codeset components select
     the intended catalog before a later valid NLSPATH entry.  */
  char *locale_cat = xasprintf ("%s/pt_BR.UTF-8-test2.cat", tmpdir);
  xsymlink (test2_cat, locale_cat);
  add_temp_file (locale_cat);
  char *nlspath_full = xasprintf ("%s/%%L-%%N.cat:%s/test1.cat",
				  tmpdir, objpfx);
  char *nlspath_components
    = xasprintf ("%s/%%l_%%t.%%c-%%N.cat:%s/test1.cat", tmpdir, objpfx);

  check_message (nlspath_full, "pt_BR.UTF-8", "test2");
  check_message (nlspath_components, "pt_BR.UTF-8", "test2");

  static const char *const bad_langs[] = { "..", "../de", "de..." };
  for (size_t i = 0; i < sizeof (bad_langs) / sizeof (bad_langs[0]); ++i)
    {
      TEST_COMPARE (setenv ("NLSPATH", nlspath_tmp, 1), 0);
      TEST_COMPARE (setenv ("LANG", bad_langs[i], 1), 0);
      cd = catopen ("test2", 0);
      TEST_VERIFY (cd != (nl_catd) -1);
      if (cd != (nl_catd) -1)
	{
	  TEST_COMPARE_STRING (catgets (cd, 42, 1, "fallback"),
			       "Explicitly assigned #2");
	  TEST_COMPARE (catclose (cd), 0);
	}
    }

  free (nlspath_tmp);
  free (nlspath_components);
  free (nlspath_full);
  free (locale_cat);
  free (ccat);
  free (cdir);
  free (tmpdir);

  /* Verify NL_CAT_LOCALE continues to work with a valid locale, and
     rejects a slash-prefixed locale name returned by setlocale.  */
  xsetlocale (LC_MESSAGES, "de_DE.ISO-8859-1");
  TEST_COMPARE (setenv ("NLSPATH", nlspath_l, 1), 0);
  cd = catopen ("libc", NL_CAT_LOCALE);
  TEST_VERIFY_EXIT (cd != (nl_catd) -1);
  TEST_COMPARE (catclose (cd), 0);

  /* With LOCPATH set (as under "make check"), directory-based locale
     lookup must accept a leading '/'; without LOCPATH it may fail if
     only locale-archive is installed.  */
  if (getenv ("LOCPATH") != NULL)
    {
      xsetlocale (LC_MESSAGES, "/de_DE.ISO-8859-1");
      check_rejected (nlspath_l, NULL, "libc", NL_CAT_LOCALE);
    }
  else if (setlocale (LC_MESSAGES, "/de_DE.ISO-8859-1") != NULL)
    check_rejected (nlspath_l, NULL, "libc", NL_CAT_LOCALE);

  xsetlocale (LC_MESSAGES, "C");

  free (test2_cat);
  free (abs_de);
  free (nlspath_de_c);
  free (nlspath_de_L);
  free (nlspath_l);
  free (nlspath_L);
  free (objpfx);

  return 0;
}

#include <support/test-driver.c>
