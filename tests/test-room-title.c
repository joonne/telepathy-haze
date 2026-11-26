#include <glib.h>

#include "src/room-title.h"

static void
test_conversation_title_is_room_title (void)
{
  gchar *title = haze_room_title ("GameNight", "chat-100123");

  g_assert_cmpstr (title, ==, "GameNight");
  g_free (title);
}

static void
test_room_name_is_no_title (void)
{
  /* libpurple falls back to the room name when no title is set */
  gchar *title = haze_room_title ("chat-100123", "chat-100123");

  g_assert_cmpstr (title, ==, "");
  g_free (title);
}

static void
test_no_conversation_is_no_title (void)
{
  gchar *title = haze_room_title (NULL, "chat-100123");

  g_assert_cmpstr (title, ==, "");
  g_free (title);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/room-title/conversation-title",
      test_conversation_title_is_room_title);
  g_test_add_func ("/room-title/room-name", test_room_name_is_no_title);
  g_test_add_func ("/room-title/no-conversation",
      test_no_conversation_is_no_title);
  return g_test_run ();
}
