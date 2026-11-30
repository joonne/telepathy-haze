#include <glib.h>

#include "src/media-note.h"

static void
test_content_type_tells_the_kind (void)
{
  g_assert_true (haze_media_kind ("image/jpeg") == HAZE_MEDIA_IMAGE);
  g_assert_true (haze_media_kind ("video/mp4") == HAZE_MEDIA_VIDEO);
  g_assert_true (haze_media_kind ("audio/ogg") == HAZE_MEDIA_AUDIO);
  g_assert_true (haze_media_kind ("application/pdf") == HAZE_MEDIA_FILE);
  g_assert_true (haze_media_kind (NULL) == HAZE_MEDIA_FILE);
}

static void
test_each_kind_goes_where_the_phones_apps_look (void)
{
  g_assert_cmpstr (haze_media_folder (HAZE_MEDIA_IMAGE), ==, "Pictures/Telegram");
  g_assert_cmpstr (haze_media_folder (HAZE_MEDIA_VIDEO), ==, "Videos/Telegram");
  g_assert_cmpstr (haze_media_folder (HAZE_MEDIA_AUDIO), ==, "Music/Telegram");
  g_assert_cmpstr (haze_media_folder (HAZE_MEDIA_FILE), ==, "Documents/Telegram");
}

static void
test_notes_tell_where_it_went (void)
{
  gchar *saved = haze_media_note (HAZE_MEDIA_IMAGE, TRUE);
  gchar *unsaved = haze_media_note (HAZE_MEDIA_FILE, FALSE);

  g_assert_cmpstr (saved, ==, "[image] saved in Pictures/Telegram");
  g_assert_cmpstr (unsaved, ==, "[file] could not be saved");
  g_free (saved);
  g_free (unsaved);
}

static void
test_stored_images_are_known_by_their_first_bytes (void)
{
  static const guchar jpeg[] = { 0xff, 0xd8, 0xff, 0xe0 };
  static const guchar png[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
  static const guchar gif[] = { 'G', 'I', 'F', '8', '9', 'a' };
  static const guchar webp[] = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'E', 'B', 'P' };
  static const guchar other[] = { 'h', 'i' };

  g_assert_cmpstr (haze_media_image_type (jpeg, sizeof jpeg), ==, "image/jpeg");
  g_assert_cmpstr (haze_media_image_type (png, sizeof png), ==, "image/png");
  g_assert_cmpstr (haze_media_image_type (gif, sizeof gif), ==, "image/gif");
  g_assert_cmpstr (haze_media_image_type (webp, sizeof webp), ==, "image/webp");
  g_assert_null (haze_media_image_type (other, sizeof other));
}

static gboolean
taken (const gchar *path, gpointer data)
{
  return g_strv_contains ((const gchar * const *) data, path);
}

static void
test_an_existing_file_is_not_overwritten (void)
{
  const gchar *existing[] = { "/m/a.jpg", "/m/a-1.jpg", NULL };
  gchar *next = haze_media_unused_path ("/m", "a.jpg", taken, (gpointer) existing);
  gchar *free_name = haze_media_unused_path ("/m", "b", taken, (gpointer) existing);

  g_assert_cmpstr (next, ==, "/m/a-2.jpg");
  g_assert_cmpstr (free_name, ==, "/m/b");
  g_free (next);
  g_free (free_name);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/media-note/kind", test_content_type_tells_the_kind);
  g_test_add_func ("/media-note/folder", test_each_kind_goes_where_the_phones_apps_look);
  g_test_add_func ("/media-note/note", test_notes_tell_where_it_went);

  g_test_add_func ("/media-note/image-type", test_stored_images_are_known_by_their_first_bytes);
  g_test_add_func ("/media-note/unused-path", test_an_existing_file_is_not_overwritten);

  return g_test_run ();
}
