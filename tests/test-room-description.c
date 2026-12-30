#include <glib.h>

#include "src/room-description.h"

static void
test_no_topic_is_no_description (void)
{
  gchar *description = haze_room_description (NULL);

  g_assert_cmpstr (description, ==, "");
  g_free (description);
}

static void
test_topic_is_description (void)
{
  /* tdlib-purple gives a Telegram group's description as its topic */
  gchar *description = haze_room_description ("Weekly reads");

  g_assert_cmpstr (description, ==, "Weekly reads");
  g_free (description);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/room-description/no-topic", test_no_topic_is_no_description);
  g_test_add_func ("/room-description/topic", test_topic_is_description);
  return g_test_run ();
}
