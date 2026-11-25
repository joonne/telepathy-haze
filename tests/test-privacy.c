#include <glib.h>

#include "src/privacy.h"

static void
test_message_summary_has_size_and_flags_only (void)
{
  gchar *summary = haze_message_summary ("hello", PURPLE_MESSAGE_SYSTEM);

  g_assert_cmpstr (summary, ==, "5-byte message, flags 0x4");
  g_free (summary);
}

static void
test_message_summary_accepts_null_text (void)
{
  gchar *summary = haze_message_summary (NULL, 0);

  g_assert_cmpstr (summary, ==, "0-byte message, flags 0x0");
  g_free (summary);
}

static void
test_purple_debug_is_dropped_when_nobody_listens (void)
{
  g_assert_cmpint (haze_purple_debug_destination (FALSE, FALSE),
      ==, HAZE_PURPLE_DEBUG_DROP);
}

static void
test_purple_debug_goes_to_enabled_debug_sender (void)
{
  g_assert_cmpint (haze_purple_debug_destination (FALSE, TRUE),
      ==, HAZE_PURPLE_DEBUG_SENDER);
}

static void
test_purple_debug_is_logged_when_explicitly_requested (void)
{
  g_assert_cmpint (haze_purple_debug_destination (TRUE, FALSE),
      ==, HAZE_PURPLE_DEBUG_LOG);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/privacy/message-summary",
      test_message_summary_has_size_and_flags_only);

  g_test_add_func ("/privacy/message-summary/null",
      test_message_summary_accepts_null_text);

  g_test_add_func ("/privacy/purple-debug/nobody-listens",
      test_purple_debug_is_dropped_when_nobody_listens);

  g_test_add_func ("/privacy/purple-debug/sender-enabled",
      test_purple_debug_goes_to_enabled_debug_sender);

  g_test_add_func ("/privacy/purple-debug/requested",
      test_purple_debug_is_logged_when_explicitly_requested);

  return g_test_run ();
}
