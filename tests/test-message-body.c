#include <glib.h>

#include "src/message-body.h"

static void
test_inline_image_becomes_placeholder (void)
{
  gchar *body = haze_markup_replace_images ("<img id=\"1\">");

  g_assert_cmpstr (body, ==, "[image]");
  g_free (body);
}

static void
test_caption_is_kept_after_placeholder (void)
{
  /* tdlib-purple's photo markup: makeInlineImageText, then the caption */
  gchar *body = haze_markup_replace_images ("\n<img id=\"3\">\nnice view");

  g_assert_cmpstr (body, ==, "\n[image]\nnice view");
  g_free (body);
}

static void
test_upper_case_image_tag_is_replaced (void)
{
  gchar *body = haze_markup_replace_images ("<IMG ID=\"2\">");

  g_assert_cmpstr (body, ==, "[image]");
  g_free (body);
}

static void
test_markup_without_image_is_unchanged (void)
{
  gchar *body = haze_markup_replace_images ("<b>hi</b> there");

  g_assert_cmpstr (body, ==, "<b>hi</b> there");
  g_free (body);
}

static void
test_unterminated_image_tag_is_left_alone (void)
{
  gchar *body = haze_markup_replace_images ("a <img id=\"4\"");

  g_assert_cmpstr (body, ==, "a <img id=\"4\"");
  g_free (body);
}

static void
test_null_markup_gives_empty_body (void)
{
  gchar *body = haze_markup_replace_images (NULL);

  g_assert_cmpstr (body, ==, "");
  g_free (body);
}

/* A sink that saves nothing but records what it was asked, and answers
 * with a note naming it. */
typedef struct {
  GString *asked;
  gboolean saves;
} FakeSink;

static gchar *
fake_image (guint id, gpointer data)
{
  FakeSink *fake = data;

  g_string_append_printf (fake->asked, "image %u;", id);
  return fake->saves ? g_strdup_printf ("[image %u saved]", id) : NULL;
}

static gchar *
fake_file (const gchar *path, gpointer data)
{
  FakeSink *fake = data;

  g_string_append_printf (fake->asked, "file %s;", path);
  return fake->saves ? g_strdup ("[file saved]") : NULL;
}

static gchar *
save_media (const gchar *markup, gboolean saves, gchar **asked)
{
  FakeSink fake = { g_string_new (NULL), saves };
  HazeMediaSink sink = { fake_image, fake_file, &fake };
  gchar *body = haze_markup_save_media (markup, &sink);

  *asked = g_string_free (fake.asked, FALSE);
  return body;
}

static void
test_stored_image_is_saved (void)
{
  gchar *asked;
  gchar *body = save_media ("<img id=\"3\">\nnice view", TRUE, &asked);

  g_assert_cmpstr (body, ==, "[image 3 saved]\nnice view");
  g_assert_cmpstr (asked, ==, "image 3;");
  g_free (body);
  g_free (asked);
}

static void
test_image_file_is_saved (void)
{
  gchar *asked;
  gchar *body = save_media ("<img src=\"file:///td/photo.jpg\">", TRUE, &asked);

  g_assert_cmpstr (body, ==, "[file saved]");
  g_assert_cmpstr (asked, ==, "file /td/photo.jpg;");
  g_free (body);
  g_free (asked);
}

/* tdlib-purple's showGenericFileInline: a link to the downloaded file. */
static void
test_linked_file_is_saved_in_place_of_the_link (void)
{
  gchar *asked;
  gchar *body = save_media ("<a href=\"file:///td/doc.pdf\">doc.pdf (12 kB)</a>\nsee", TRUE, &asked);

  g_assert_cmpstr (body, ==, "[file saved]\nsee");
  g_assert_cmpstr (asked, ==, "file /td/doc.pdf;");
  g_free (body);
  g_free (asked);
}

static void
test_unsaved_media_keeps_its_placeholder_and_link_text (void)
{
  gchar *asked;
  gchar *body = save_media ("<img id=\"3\"> <a href=\"file:///td/doc.pdf\">doc.pdf</a>",
      FALSE, &asked);

  g_assert_cmpstr (body, ==, "[image] doc.pdf");
  g_free (body);
  g_free (asked);
}

static void
test_web_links_are_left_alone (void)
{
  gchar *asked;
  gchar *body = save_media ("<a href=\"https://example.org\">site</a>", TRUE, &asked);

  g_assert_cmpstr (body, ==, "<a href=\"https://example.org\">site</a>");
  g_assert_cmpstr (asked, ==, "");
  g_free (body);
  g_free (asked);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/message-body/inline-image",
      test_inline_image_becomes_placeholder);

  g_test_add_func ("/message-body/caption",
      test_caption_is_kept_after_placeholder);

  g_test_add_func ("/message-body/upper-case",
      test_upper_case_image_tag_is_replaced);

  g_test_add_func ("/message-body/no-image",
      test_markup_without_image_is_unchanged);

  g_test_add_func ("/message-body/unterminated",
      test_unterminated_image_tag_is_left_alone);

  g_test_add_func ("/message-body/null",
      test_null_markup_gives_empty_body);

  g_test_add_func ("/message-body/save-stored-image", test_stored_image_is_saved);
  g_test_add_func ("/message-body/save-image-file", test_image_file_is_saved);
  g_test_add_func ("/message-body/save-linked-file",
      test_linked_file_is_saved_in_place_of_the_link);
  g_test_add_func ("/message-body/unsaved", test_unsaved_media_keeps_its_placeholder_and_link_text);
  g_test_add_func ("/message-body/web-link", test_web_links_are_left_alone);

  return g_test_run ();
}
