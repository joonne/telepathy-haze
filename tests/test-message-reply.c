#include <glib.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/message-reply.h"

/* A reply names the message it replies to by its token, the sender of that
 * message and the text it quotes, in the keys telepathy-signal uses, so that
 * commhistoryd keeps them for the UI to draw the quote. */
static void
test_reply_names_what_it_replies_to (void)
{
  TpMessage *message = tp_client_message_new ();
  HazeReplyLink *reply = haze_reply_link_new ("5:7", "id42", "See you");
  const GHashTable *header;

  haze_message_set_reply (message, reply);

  header = tp_message_peek (message, 0);
  g_assert_cmpstr (tp_asv_get_string (header, "x-reply-to"), ==, "5:7");
  g_assert_cmpstr (tp_asv_get_string (header, "x-reply-to-sender"), ==, "id42");
  g_assert_cmpstr (tp_asv_get_string (header, "x-reply-to-text"), ==, "See you");

  haze_reply_link_free (reply);
  g_object_unref (message);
}

/* A reply to our own message names no sender. */
static void
test_reply_to_ours_names_no_sender (void)
{
  TpMessage *message = tp_client_message_new ();
  HazeReplyLink *reply = haze_reply_link_new ("5:7", "", "See you");

  haze_message_set_reply (message, reply);

  g_assert_null (tp_asv_get_string (tp_message_peek (message, 0), "x-reply-to-sender"));
  g_assert_cmpstr (tp_asv_get_string (tp_message_peek (message, 0), "x-reply-to"), ==, "5:7");

  haze_reply_link_free (reply);
  g_object_unref (message);
}

/* A message that replies to nothing gets no reply keys. */
static void
test_no_reply_sets_nothing (void)
{
  TpMessage *message = tp_client_message_new ();

  haze_message_set_reply (message, NULL);

  g_assert_null (tp_asv_get_string (tp_message_peek (message, 0), "x-reply-to"));

  g_object_unref (message);
}

/* Like message tokens, the replied message's token is an opaque id; the NULL
 * that ends the prpl's scope, or anything else, is no reply. */
static void
test_link_needs_a_token (void)
{
  g_assert_null (haze_reply_link_new (NULL, NULL, NULL));
  g_assert_null (haze_reply_link_new ("", "id42", "See you"));
  g_assert_null (haze_reply_link_new ("5:7 and text", "id42", "See you"));
}

/* Without a quoted text the reply still links to its message. */
static void
test_link_without_text_has_empty_text (void)
{
  HazeReplyLink *reply = haze_reply_link_new ("5:7", NULL, NULL);

  g_assert_nonnull (reply);
  g_assert_cmpstr (reply->text, ==, "");
  g_assert_null (reply->sender);

  haze_reply_link_free (reply);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/message-reply/names-what-it-replies-to",
      test_reply_names_what_it_replies_to);
  g_test_add_func ("/message-reply/to-ours-names-no-sender",
      test_reply_to_ours_names_no_sender);
  g_test_add_func ("/message-reply/none-sets-nothing", test_no_reply_sets_nothing);
  g_test_add_func ("/message-reply/link-needs-a-token", test_link_needs_a_token);
  g_test_add_func ("/message-reply/link-without-text-has-empty-text",
      test_link_without_text_has_empty_text);
  return g_test_run ();
}
