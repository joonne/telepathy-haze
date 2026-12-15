#include <glib.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/message-reaction.h"

/* A message of a header and a body, as Haze makes one to receive. */
static TpMessage *
two_parts (void)
{
  TpMessage *message = tp_client_message_new ();

  tp_message_append_part (message);
  return message;
}

/* A reaction names the message reacted to by its token and the emoji, in our
 * extension keys, and tells of itself with a silent line: commhistoryd keeps
 * it on that message. */
static void
test_reaction_names_its_message_and_emoji (void)
{
  TpMessage *message = two_parts ();
  const GHashTable *header;
  const GHashTable *body;

  haze_message_set_reaction (message, "chat/42", "👍", "Ada reacted 👍");

  header = tp_message_peek (message, 0);
  g_assert_cmpstr (tp_asv_get_string (header, "x-reaction-to"), ==, "chat/42");
  g_assert_cmpstr (tp_asv_get_string (header, "x-reaction"), ==, "👍");
  g_assert_true (tp_asv_get_boolean (header, "silent", NULL));
  g_assert_cmpuint (tp_asv_get_uint32 (header, "message-type", NULL), ==,
      TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL);
  body = tp_message_peek (message, 1);
  g_assert_cmpstr (tp_asv_get_string (body, "content-type"), ==, "text/plain");
  g_assert_cmpstr (tp_asv_get_string (body, "content"), ==, "Ada reacted 👍");

  g_object_unref (message);
}

/* Taken away, the reaction has no emoji. */
static void
test_removal_has_no_emoji (void)
{
  TpMessage *message = two_parts ();

  haze_message_set_reaction (message, "chat/42", "", "");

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
