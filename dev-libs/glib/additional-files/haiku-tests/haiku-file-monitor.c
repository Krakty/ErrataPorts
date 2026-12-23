/* SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Haiku GFileMonitor test (HaikuPorts issue 12621).
 *
 * Monitors a directory and a single file and checks that create, change,
 * attribute change, rename, move in/out and delete events arrive within 1 s,
 * with the right GFileMonitorEvent and names.  Fails before the Haiku backend
 * exists: g_file_monitor_directory() errors out with "Unable to find default
 * local file monitor type", and file monitors fall back to GPollFileMonitor.
 *
 * Build: gcc haiku-file-monitor.c -o haiku-file-monitor $(pkg-config --cflags --libs gio-2.0)
 */

#include <gio/gio.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
  GFileMonitorEvent type;
  gchar *file;
  gchar *other;
} Event;

static GPtrArray *events;
static int failures;

static void
event_free (gpointer p)
{
  Event *e = p;
  g_free (e->file);
  g_free (e->other);
  g_free (e);
}

static const char *
event_name (GFileMonitorEvent type)
{
  GEnumClass *klass = g_type_class_ref (G_TYPE_FILE_MONITOR_EVENT);
  GEnumValue *value = g_enum_get_value (klass, type);
  const char *name = value ? value->value_nick : "?";
  g_type_class_unref (klass);
  return name;
}

static void
changed (GFileMonitor *monitor, GFile *file, GFile *other,
         GFileMonitorEvent type, gpointer data)
{
  Event *e = g_new0 (Event, 1);
  e->type = type;
  e->file = g_file_get_basename (file);
  e->other = other ? g_file_get_basename (other) : NULL;
  printf ("    [%s] %s %s%s\n", (const char *) data, event_name (type), e->file,
          e->other ? g_strdup_printf (" -> %s", e->other) : "");
  g_ptr_array_add (events, e);
}

static gboolean
find_event (GFileMonitorEvent type, const char *file, const char *other)
{
  guint i;
  for (i = 0; i < events->len; i++)
    {
      Event *e = g_ptr_array_index (events, i);
      if (e->type == type && (file == NULL || g_strcmp0 (e->file, file) == 0)
          && (other == NULL || g_strcmp0 (e->other, other) == 0))
        return TRUE;
    }
  return FALSE;
}

/* Iterate the main context until the event shows up or 1 s has passed. */
static void
expect (const char *step, GFileMonitorEvent type, const char *file, const char *other)
{
  gint64 deadline = g_get_monotonic_time () + G_USEC_PER_SEC;
  gint64 start = g_get_monotonic_time ();

  while (!find_event (type, file, other) && g_get_monotonic_time () < deadline)
    g_main_context_iteration (NULL, FALSE), g_usleep (2000);

  if (find_event (type, file, other))
    printf ("ok   %-28s %s %s%s%s after %d ms\n", step, event_name (type), file ? file : "*",
            other ? " -> " : "", other ? other : "",
            (int) ((g_get_monotonic_time () - start) / 1000));
  else
    {
      printf ("FAIL %-28s no %s for %s%s%s within 1 s\n", step, event_name (type), file ? file : "*",
              other ? " -> " : "", other ? other : "");
      failures++;
    }
}

static void
settle (void)
{
  gint64 end = g_get_monotonic_time () + 100 * 1000;
  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (2000);
  g_ptr_array_set_size (events, 0);
}

int
main (int argc, char **argv)
{
  GError *error = NULL;
  gchar *base = g_dir_make_tmp ("haiku-file-monitor-XXXXXX", &error);
  gchar *dir = g_build_filename (base, "watched", NULL);
  gchar *outside = g_build_filename (base, "outside", NULL);
  gchar *a = g_build_filename (dir, "a.txt", NULL);
  gchar *b = g_build_filename (dir, "b.txt", NULL);
  gchar *c = g_build_filename (outside, "c.txt", NULL);
  gchar *sub = g_build_filename (dir, "subdir", NULL);
  gchar *single = g_build_filename (base, "single.txt", NULL);
  GFile *dir_file, *single_file;
  GFileMonitor *dir_monitor, *file_monitor;
  FILE *f;

  g_assert_no_error (error);
  g_mkdir (dir, 0755);
  g_mkdir (outside, 0755);
  events = g_ptr_array_new_with_free_func (event_free);

  dir_file = g_file_new_for_path (dir);
  dir_monitor = g_file_monitor_directory (dir_file, G_FILE_MONITOR_WATCH_MOVES, NULL, &error);
  if (dir_monitor == NULL)
    {
      printf ("FAIL g_file_monitor_directory: %s\n", error->message);
      return 1;
    }
  printf ("directory monitor type: %s\n", G_OBJECT_TYPE_NAME (dir_monitor));
  if (strcmp (G_OBJECT_TYPE_NAME (dir_monitor), "GHaikuFileMonitor") != 0)
    {
      printf ("FAIL expected GHaikuFileMonitor\n");
      failures++;
    }
  g_signal_connect (dir_monitor, "changed", G_CALLBACK (changed), "dir");

  /* a file monitor on a file that does not exist yet */
  single_file = g_file_new_for_path (single);
  file_monitor = g_file_monitor_file (single_file, G_FILE_MONITOR_WATCH_MOVES, NULL, &error);
  g_assert_no_error (error);
  printf ("file monitor type: %s\n", G_OBJECT_TYPE_NAME (file_monitor));
  if (strcmp (G_OBJECT_TYPE_NAME (file_monitor), "GHaikuFileMonitor") != 0)
    {
      printf ("FAIL expected GHaikuFileMonitor\n");
      failures++;
    }
  g_signal_connect (file_monitor, "changed", G_CALLBACK (changed), "file");
  settle ();

  /* directory monitor */
  f = fopen (a, "w");
  fclose (f);
  expect ("create", G_FILE_MONITOR_EVENT_CREATED, "a.txt", NULL);
  settle ();

  f = fopen (a, "a");
  fputs ("some content\n", f);
  fclose (f);
  expect ("modify", G_FILE_MONITOR_EVENT_CHANGED, "a.txt", NULL);
  expect ("modify (close)", G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT, "a.txt", NULL);
  settle ();

  g_chmod (a, 0600);
  expect ("chmod", G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED, "a.txt", NULL);
  settle ();

  g_rename (a, b);
  expect ("rename", G_FILE_MONITOR_EVENT_RENAMED, "a.txt", "b.txt");
  settle ();

  g_rename (b, c);
  expect ("move out", G_FILE_MONITOR_EVENT_MOVED_OUT, "b.txt", "c.txt");
  settle ();

  g_rename (c, a);
  expect ("move in", G_FILE_MONITOR_EVENT_MOVED_IN, "a.txt", "c.txt");
  settle ();

  g_unlink (a);
  expect ("delete", G_FILE_MONITOR_EVENT_DELETED, "a.txt", NULL);
  settle ();

  g_mkdir (sub, 0755);
  expect ("mkdir", G_FILE_MONITOR_EVENT_CREATED, "subdir", NULL);
  settle ();

  g_rmdir (sub);
  expect ("rmdir", G_FILE_MONITOR_EVENT_DELETED, "subdir", NULL);
  settle ();

  /* file monitor */
  f = fopen (single, "w");
  fputs ("one\n", f);
  fclose (f);
  expect ("file: create", G_FILE_MONITOR_EVENT_CREATED, "single.txt", NULL);
  settle ();

  f = fopen (single, "a");
  fputs ("two\n", f);
  fclose (f);
  expect ("file: modify", G_FILE_MONITOR_EVENT_CHANGED, "single.txt", NULL);
  settle ();

  /* atomic replace (temporary file + rename) reports RENAMED onto the name */
  g_file_set_contents (single, "three\n", -1, NULL);
  expect ("file: atomic replace", G_FILE_MONITOR_EVENT_RENAMED, NULL, "single.txt");
  settle ();

  g_unlink (single);
  expect ("file: delete", G_FILE_MONITOR_EVENT_DELETED, "single.txt", NULL);
  settle ();

  /* the monitored directory itself */
  g_rmdir (dir);
  expect ("remove watched dir", G_FILE_MONITOR_EVENT_DELETED, "watched", NULL);

  g_file_monitor_cancel (dir_monitor);
  g_file_monitor_cancel (file_monitor);
  g_object_unref (dir_monitor);
  g_object_unref (file_monitor);
  g_rmdir (outside);
  g_rmdir (base);

  printf ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
