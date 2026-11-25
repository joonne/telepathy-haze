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

  return g_test_run ();
}
