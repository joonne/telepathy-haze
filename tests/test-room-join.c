#include <glib.h>

#include "src/room-join.h"

static void
test_missing_conversation_needs_join (void)
{
  g_assert_true (haze_room_needs_join (FALSE, FALSE));
}

static void
test_joined_conversation_needs_no_join (void)
{
  g_assert_false (haze_room_needs_join (TRUE, FALSE));
}

static void
test_left_conversation_needs_join (void)
{
  /* after a reconnect the conversation is left and its chat id stale */
  g_assert_true (haze_room_needs_join (TRUE, TRUE));
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/room-join/missing-conversation",
      test_missing_conversation_needs_join);
  g_test_add_func ("/room-join/joined-conversation",
      test_joined_conversation_needs_no_join);
  g_test_add_func ("/room-join/left-conversation",
      test_left_conversation_needs_join);
  return g_test_run ();
}
