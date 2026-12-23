/* SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Haiku g_get_system_data_dirs() / g_get_system_config_dirs() test.
 *
 * With XDG_DATA_DIRS and XDG_CONFIG_DIRS unset, both must list every Haiku
 * installation location: ~/config/non-packaged, ~/config,
 * /boot/system/non-packaged and /boot/system.  Before the fix only
 * /boot/system/data and /boot/system/settings were returned, so data installed
 * with pkgman -H (~/config/data) or by hand (non-packaged) was not found, e.g.
 * GSettings schemas.  When the variables are set they still win.
 *
 * Usage: haiku-data-dirs          (variables unset)
 *        haiku-data-dirs --env    (checks XDG_DATA_DIRS=/a:/b, XDG_CONFIG_DIRS=/c)
 */

#include <glib.h>
#include <stdio.h>
#include <string.h>

static int
check (const char *what, const gchar * const *got, const char *expected)
{
  gchar *joined = g_strjoinv (":", (gchar **) got);
  int ok = strcmp (joined, expected) == 0;

  printf ("%s %s\n     got:      %s\n     expected: %s\n", ok ? "ok  " : "FAIL",
          what, joined, expected);
  g_free (joined);
  return ok ? 0 : 1;
}

int
main (int argc, char **argv)
{
  int failures = 0;

  if (argc > 1 && strcmp (argv[1], "--env") == 0)
    {
      g_setenv ("XDG_DATA_DIRS", "/a:/b", TRUE);
      g_setenv ("XDG_CONFIG_DIRS", "/c", TRUE);
      failures += check ("system data dirs (XDG_DATA_DIRS set)",
                         g_get_system_data_dirs (), "/a:/b");
      failures += check ("system config dirs (XDG_CONFIG_DIRS set)",
                         g_get_system_config_dirs (), "/c");
    }
  else
    {
      g_unsetenv ("XDG_DATA_DIRS");
      g_unsetenv ("XDG_CONFIG_DIRS");
      failures += check ("system data dirs",
                         g_get_system_data_dirs (),
                         "/boot/home/config/non-packaged/data:/boot/home/config/data:"
                         "/boot/system/non-packaged/data:/boot/system/data");
      failures += check ("system config dirs",
                         g_get_system_config_dirs (),
                         "/boot/home/config/non-packaged/settings:/boot/home/config/settings:"
                         "/boot/system/non-packaged/settings:/boot/system/settings");
    }

  printf ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
