#include <glib.h>

#include "src/share-request.h"

/* A resource as Sailfish.Share's replaceFileResourcesWithFileDescriptors
 * makes it: the file's descriptor (an index into the message's fds), name
 * and type. */
static GVariant *
resource (gint32 handle, const gchar *name, const gchar *type)
{
  GVariantBuilder map;

  g_variant_builder_init (&map, G_VARIANT_TYPE_VARDICT);
  if (handle >= 0)
    {
      g_variant_builder_add (&map, "{sv}", "fileDescriptor", g_variant_new_handle (handle));
    }
  g_variant_builder_add (&map, "{sv}", "name", g_variant_new_string (name));
  g_variant_builder_add (&map, "{sv}", "size", g_variant_new_int64 (5));
  g_variant_builder_add (&map, "{sv}", "type", g_variant_new_string (type));
  return g_variant_builder_end (&map);
}

static GVariant *
configuration (GVariant *first, GVariant *second)
{
  GVariantBuilder resources;
  GVariantBuilder map;

  g_variant_builder_init (&resources, G_VARIANT_TYPE ("av"));
  g_variant_builder_add (&resources, "v", first);
  if (second != NULL)
    {
      g_variant_builder_add (&resources, "v", second);
    }
  g_variant_builder_init (&map, G_VARIANT_TYPE_VARDICT);
  g_variant_builder_add (&map, "{sv}", "mimeType", g_variant_new_string ("image/jpeg"));
  g_variant_builder_add (&map, "{sv}", "resources", g_variant_builder_end (&resources));
  return g_variant_ref_sink (g_variant_builder_end (&map));
}

static void
test_files_come_from_the_resources (void)
{
  GVariant *shared = configuration (resource (0, "view.jpg", "image/jpeg"),
      resource (1, "notes.pdf", "application/pdf"));
  GPtrArray *files = haze_share_files (shared);
  const HazeShareFile *first;
  const HazeShareFile *second;

  g_assert_cmpuint (files->len, ==, 2);
  first = g_ptr_array_index (files, 0);
  second = g_ptr_array_index (files, 1);
  g_assert_cmpint (first->handle, ==, 0);
  g_assert_cmpstr (first->name, ==, "view.jpg");
  g_assert_cmpstr (first->type, ==, "image/jpeg");
  g_assert_cmpint (second->handle, ==, 1);
  g_assert_cmpstr (second->name, ==, "notes.pdf");
  g_ptr_array_unref (files);
  g_variant_unref (shared);
}

static void
test_resources_without_a_descriptor_are_left_out (void)
{
  GVariant *shared = configuration (resource (-1, "view.jpg", "image/jpeg"), NULL);
  GPtrArray *files = haze_share_files (shared);

  g_assert_cmpuint (files->len, ==, 0);
  g_ptr_array_unref (files);
  g_variant_unref (shared);
}

/* A name never leads out of the folder the file is written to. */
static void
test_names_are_plain_file_names (void)
{
  GVariant *shared = configuration (resource (0, "../../.bashrc", "text/plain"),
      resource (1, "", "image/png"));
  GPtrArray *files = haze_share_files (shared);

  g_assert_cmpstr (((HazeShareFile *) g_ptr_array_index (files, 0))->name, ==, ".bashrc");
  g_assert_cmpstr (((HazeShareFile *) g_ptr_array_index (files, 1))->name, ==, "file");
  g_ptr_array_unref (files);
  g_variant_unref (shared);
}

/* Telegram photos are JPEG or PNG; anything else keeps its form as a
 * document (a GIF its animation, for one). */
static void
test_jpeg_and_png_go_as_photos (void)
{
  g_assert_true (haze_share_is_photo ("image/jpeg", 1000));
  g_assert_true (haze_share_is_photo ("image/png", 1000));
  g_assert_false (haze_share_is_photo ("image/gif", 1000));
  g_assert_false (haze_share_is_photo ("image/webp", 1000));
  g_assert_false (haze_share_is_photo ("application/pdf", 1000));
  g_assert_false (haze_share_is_photo (NULL, 1000));
}

/* Telegram takes photos up to 10 MB; a larger one goes whole, as a
 * document. */
static void
test_large_images_go_as_documents (void)
{
  g_assert_true (haze_share_is_photo ("image/jpeg", HAZE_SHARE_LARGEST_PHOTO));
  g_assert_false (haze_share_is_photo ("image/jpeg", HAZE_SHARE_LARGEST_PHOTO + 1));
}

/* tdlib-purple sends each <img> as a photo, with the text after it as its
 * caption. */
static void
test_the_caption_follows_the_first_photo (void)
{
  const guint ids[] = { 3, 4 };
  gchar *markup = haze_share_markup ("Look & see\nthis", ids, 2);

  g_assert_cmpstr (markup, ==, "<img id=\"3\">Look &amp; see<br>this<img id=\"4\">");
  g_free (markup);
}

static void
test_a_caption_alone_is_a_text_message (void)
{
  gchar *markup = haze_share_markup ("Notes <3", NULL, 0);

  g_assert_cmpstr (markup, ==, "Notes &lt;3");
  g_free (markup);
}

static void
test_nothing_to_say_is_no_message (void)
{
  g_assert_null (haze_share_markup ("", NULL, 0));
  g_assert_null (haze_share_markup (NULL, NULL, 0));
}

/* What Messages shows for the share, as for Signal. */
static void
test_the_history_tells_the_caption_and_each_file (void)
{
  GVariant *shared = configuration (resource (0, "view.jpg", "image/jpeg"),
      resource (1, "notes.pdf", "application/pdf"));
  GPtrArray *files = haze_share_files (shared);
  gchar *with_caption = haze_share_text ("Katso", files);
  gchar *without = haze_share_text ("", files);

  g_assert_cmpstr (with_caption, ==, "Katso\n[image] view.jpg\n[file] notes.pdf");
  g_assert_cmpstr (without, ==, "[image] view.jpg\n[file] notes.pdf");
  g_free (with_caption);
  g_free (without);
  g_ptr_array_unref (files);
  g_variant_unref (shared);
}

/* The account page lists the groups by title, as Signal's does. */
static void
test_groups_are_sorted_by_title (void)
{
  GPtrArray *groups = g_ptr_array_new_with_free_func (haze_group_free);

  g_ptr_array_add (groups, haze_group_new ("chat3", "neighbours"));
  g_ptr_array_add (groups, haze_group_new ("chat1", "Book club"));
  g_ptr_array_add (groups, haze_group_new ("chat2", ""));
  haze_groups_sort (groups);

  g_assert_cmpstr (((HazeGroup *) groups->pdata[0])->room, ==, "chat1");
  g_assert_cmpstr (((HazeGroup *) groups->pdata[1])->room, ==, "chat2");
  g_assert_cmpstr (((HazeGroup *) groups->pdata[2])->room, ==, "chat3");
  g_ptr_array_unref (groups);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/share-request/files", test_files_come_from_the_resources);
  g_test_add_func ("/share-request/no-descriptor", test_resources_without_a_descriptor_are_left_out);
  g_test_add_func ("/share-request/names", test_names_are_plain_file_names);
  g_test_add_func ("/share-request/photos", test_jpeg_and_png_go_as_photos);
  g_test_add_func ("/share-request/large-photos", test_large_images_go_as_documents);
  g_test_add_func ("/share-request/caption", test_the_caption_follows_the_first_photo);
  g_test_add_func ("/share-request/caption-alone", test_a_caption_alone_is_a_text_message);
  g_test_add_func ("/share-request/nothing", test_nothing_to_say_is_no_message);
  g_test_add_func ("/share-request/text", test_the_history_tells_the_caption_and_each_file);
  g_test_add_func ("/share-request/groups-sorted", test_groups_are_sorted_by_title);

  return g_test_run ();
}
