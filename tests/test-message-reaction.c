#include <glib.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/message-reaction.h"

/* A reaction names the message reacted to by its token and the emoji, in our
 * extension keys, and is silent: commhistoryd keeps it on that message and
 * tells of it in its own words, so it comes as its header alone. */
static void
test_reaction_names_its_message_and_emoji (void)
{
  TpMessage *message = tp_client_message_new ();
  const GHashTable *header;

  haze_message_set_reaction (message, "chat/42", "👍");

  g_assert_cmpuint (tp_message_count_parts (message), ==, 1);
  header = tp_message_peek (message, 0);
  g_assert_cmpstr (tp_asv_get_string (header, "x-reaction-to"), ==, "chat/42");
  g_assert_cmpstr (tp_asv_get_string (header, "x-reaction"), ==, "👍");
  g_assert_true (tp_asv_get_boolean (header, "silent", NULL));
  g_assert_cmpuint (tp_asv_get_uint32 (header, "message-type", NULL), ==,
      TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL);

  g_object_unref (message);
}

/* Taken away, the reaction has no emoji. */
static void
test_removal_has_no_emoji (void)
{
  TpMessage *message = tp_client_message_new ();

  haze_message_set_reaction (message, "chat/42", "");

  g_assert_cmpstr (tp_asv_get_string (tp_message_peek (message, 0), "x-reaction"), ==, "");

  g_object_unref (message);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/message-reaction/names-its-message-and-emoji",
      test_reaction_names_its_message_and_emoji);
  g_test_add_func ("/message-reaction/removal-has-no-emoji", test_removal_has_no_emoji);
  return g_test_run ();
}
