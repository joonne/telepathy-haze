#include <glib.h>

#include "src/message-token.h"

static void
test_prpl_token_is_kept (void)
{
  gchar *token = haze_message_token_parse ("5:7");

  g_assert_cmpstr (token, ==, "5:7");
  g_free (token);
}

static void
test_null_clears_token (void)
{
  /* the NULL that ends a prpl's token scope */
  g_assert_null (haze_message_token_parse (NULL));
}

static void
test_empty_token_is_no_token (void)
{
  g_assert_null (haze_message_token_parse (""));
}

static void
test_token_with_space_is_refused (void)
{
  /* tokens are opaque ids, never text; refuse anything that could be */
  g_assert_null (haze_message_token_parse ("5:7 hello"));
}

static void
test_overlong_token_is_refused (void)
{
  gchar *long_token = g_strnfill (129, '7');

  g_assert_null (haze_message_token_parse (long_token));
  g_free (long_token);
}

static void
test_group_notice_token_is_kept (void)
{
  gchar *token = haze_message_token_parse ("-1001234:42:notice");

  g_assert_cmpstr (token, ==, "-1001234:42:notice");
  g_free (token);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/message-token/kept", test_prpl_token_is_kept);

  g_test_add_func ("/message-token/null",
      test_null_clears_token);

  g_test_add_func ("/message-token/empty",
      test_empty_token_is_no_token);

  g_test_add_func ("/message-token/not-printable",
      test_token_with_space_is_refused);

  g_test_add_func ("/message-token/too-long",
      test_overlong_token_is_refused);

  g_test_add_func ("/message-token/group-notice",
      test_group_notice_token_is_kept);

  return g_test_run ();
}
