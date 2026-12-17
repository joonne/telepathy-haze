#include <glib.h>
#include <glib/gstdio.h>
#include <libpurple/imgstore.h>
#include <libpurple/signals.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/message-attachments.h"
#include "src/received-media.h"

static const gchar png[] = "\x89PNG\r\n\x1a\n-picture";
static const gchar webp[] = "RIFF\x10\0\0\0WEBPVP8 -sticker";

/* The MIME type of the only file received. */
static const gchar *
only_type (GPtrArray *attachments)
{
  TpMessage *message = tp_client_message_new ();
  const gchar *type;

  g_assert_cmpuint (attachments->len, ==, 1);
  haze_message_add_attachments (message, attachments);
  type = g_intern_string (tp_asv_get_string (tp_message_peek (message, 1), "content-type"));
  g_object_unref (message);
  return type;
}

/* A received photo goes with its message, besides its copy in Pictures. */
static void
test_image_goes_with_the_message (void)
{
  GPtrArray *attachments = haze_attachments_new ();
  HazeMediaSink sink = haze_received_media (attachments, TRUE);
  int id = purple_imgstore_add_with_id (g_memdup2 (png, sizeof png - 1), sizeof png - 1, NULL);
  gchar *note = sink.image ((guint) id, sink.data);

  g_assert_nonnull (note);
  g_assert_cmpstr (only_type (attachments), ==, "image/png");
  g_free (note);
  g_ptr_array_unref (attachments);
}

/* A sticker stays out of the photo album, but goes with its message. */
static void
test_sticker_goes_with_the_message (void)
{
  GPtrArray *attachments = haze_attachments_new ();
  HazeMediaSink sink = haze_received_media (attachments, TRUE);
  int id = purple_imgstore_add_with_id (g_memdup2 (webp, sizeof webp - 1), sizeof webp - 1, NULL);
  gchar *note = sink.image ((guint) id, sink.data);

  g_assert_cmpstr (note, ==, "[sticker]");
  g_assert_cmpstr (only_type (attachments), ==, "image/webp");
  g_free (note);
  g_ptr_array_unref (attachments);
}

/* A file tdlib-purple downloaded goes with its message, under its name. */
static void
test_file_goes_with_the_message (void)
{
  GPtrArray *attachments = haze_attachments_new ();
  HazeMediaSink sink = haze_received_media (attachments, TRUE);
  gchar *folder = g_dir_make_tmp ("haze-download-XXXXXX", NULL);
  gchar *path = g_build_filename (folder, "notes.txt", NULL);
  TpMessage *message = tp_client_message_new ();
  gchar *note;

  g_assert_true (g_file_set_contents (path, "notes", 5, NULL));
  note = sink.file (path, sink.data);

  g_assert_nonnull (note);
  g_assert_cmpstr (only_type (attachments), ==, "text/plain");
  haze_message_add_attachments (message, attachments);
  g_assert_cmpstr (tp_asv_get_string (tp_message_peek (message, 1), "identifier"), ==, "notes.txt");
  g_object_unref (message);
  g_free (note);
  g_free (path);
  g_free (folder);
  g_ptr_array_unref (attachments);
}

/* Files in the folder under the home folder, 0 when there is none. */
static guint
files_in (const gchar *folder)
{
  gchar *path = g_build_filename (g_get_home_dir (), folder, NULL);
  GDir *dir = g_dir_open (path, 0, NULL);
  guint count = 0;

  if (dir != NULL)
    {
      while (g_dir_read_name (dir) != NULL)
        count++;
      g_dir_close (dir);
    }
  g_free (path);
  return count;
}

/* Kept out of the gallery, a photo only goes with its message, whose line
 * names its kind alone. */
static void
test_image_kept_out_of_the_gallery_only_goes_with_the_message (void)
{
  GPtrArray *attachments = haze_attachments_new ();
  HazeMediaSink sink = haze_received_media (attachments, FALSE);
  guint before = files_in ("Pictures/Telegram");
  int id = purple_imgstore_add_with_id (g_memdup2 (png, sizeof png - 1), sizeof png - 1, NULL);
  gchar *note = sink.image ((guint) id, sink.data);

  g_assert_cmpstr (note, ==, "[image]");
  g_assert_cmpstr (only_type (attachments), ==, "image/png");
  g_assert_cmpuint (files_in ("Pictures/Telegram"), ==, before);
  g_free (note);
  g_ptr_array_unref (attachments);
}

/* Likewise a downloaded file: not copied into Documents. */
static void
test_file_kept_out_of_the_gallery_only_goes_with_the_message (void)
{
  GPtrArray *attachments = haze_attachments_new ();
  HazeMediaSink sink = haze_received_media (attachments, FALSE);
  gchar *folder = g_dir_make_tmp ("haze-download-XXXXXX", NULL);
  gchar *path = g_build_filename (folder, "notes.txt", NULL);
  guint before = files_in ("Documents/Telegram");
  gchar *note;

  g_assert_true (g_file_set_contents (path, "notes", 5, NULL));
  note = sink.file (path, sink.data);

  g_assert_cmpstr (note, ==, "[file]");
  g_assert_cmpstr (only_type (attachments), ==, "text/plain");
  g_assert_cmpuint (files_in ("Documents/Telegram"), ==, before);
  g_free (note);
  g_free (path);
  g_free (folder);
  g_ptr_array_unref (attachments);
}

/* Media are saved to the gallery unless the parameters say not. */
static void
test_media_are_saved_to_the_gallery_unless_told (void)
{
  GHashTable *params = tp_asv_new (NULL, NULL);

  g_assert_true (haze_save_to_gallery (params));
  tp_asv_set_boolean (params, HAZE_SAVE_TO_GALLERY, FALSE);
  g_assert_false (haze_save_to_gallery (params));
  tp_asv_set_boolean (params, HAZE_SAVE_TO_GALLERY, TRUE);
  g_assert_true (haze_save_to_gallery (params));
  g_hash_table_unref (params);
}

int
main (int argc, char **argv)
{
  gchar *home = g_dir_make_tmp ("haze-media-XXXXXX", NULL);
  int result;

  g_setenv ("HOME", home, TRUE);
  purple_signals_init ();
  purple_imgstore_init ();
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/received-media/image", test_image_goes_with_the_message);
  g_test_add_func ("/received-media/sticker", test_sticker_goes_with_the_message);
  g_test_add_func ("/received-media/file", test_file_goes_with_the_message);
  g_test_add_func ("/received-media/saved-to-the-gallery-unless-told",
      test_media_are_saved_to_the_gallery_unless_told);
  g_test_add_func ("/received-media/image-kept-out-of-the-gallery",
      test_image_kept_out_of_the_gallery_only_goes_with_the_message);
  g_test_add_func ("/received-media/file-kept-out-of-the-gallery",
      test_file_kept_out_of_the_gallery_only_goes_with_the_message);
  result = g_test_run ();
  g_free (home);
  return result;
}
