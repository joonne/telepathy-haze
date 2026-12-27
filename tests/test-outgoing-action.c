#include <glib.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/outgoing-action.h"

static TpMessage *
sent (const gchar *key, const gchar *value, const gchar *text)
{
  TpMessage *message = tp_client_message_new ();

  if (key != NULL)
    tp_message_set_string (message, 0, key, value);
  if (text != NULL)
    {
      guint body = tp_message_append_part (message);
      tp_message_set_string (message, body, "content-type", "text/plain");
      tp_message_set_string (message, body, "content", text);
    }
  return message;
}

/* A message naming none of the messages it acts on is text to send. */
static void
test_plain_text_is_sent (void)
{
  TpMessage *message = sent ("x-commhistory-event-id", "42", "hi");

  g_assert_cmpint (haze_outgoing_action (message).kind, ==, HAZE_OUTGOING_TEXT);
  g_object_unref (message);
}

/* A reply names the message it replies to. */
static void
test_reply_names_its_message (void)
{
  TpMessage *message = sent ("x-reply-to", "5:2001", "Yes");
  HazeOutgoingAction action = haze_outgoing_action (message);

  g_assert_cmpint (action.kind, ==, HAZE_OUTGOING_REPLY);
  g_assert_cmpstr (action.target, ==, "5:2001");
  g_object_unref (message);
}

/* An edit supersedes our message, by Telepathy's own header. */
static void
test_edit_supersedes_its_message (void)
{
  TpMessage *message = sent ("supersedes", "haze-1", "hi again");
  HazeOutgoingAction action = haze_outgoing_action (message);

  g_assert_cmpint (action.kind, ==, HAZE_OUTGOING_EDIT);
  g_assert_cmpstr (action.target, ==, "haze-1");
  g_object_unref (message);
}

/* A reaction names its message and emoji, and whether it is taken away. */
static void
test_reaction_names_its_message_and_emoji (void)
{
  TpMessage *message = sent ("x-reaction-to", "5:2001", NULL);
  HazeOutgoingAction action;

  tp_message_set_string (message, 0, "x-reaction", "👍");
  tp_message_set_boolean (message, 0, "x-reaction-removed", TRUE);
  action = haze_outgoing_action (message);

  g_assert_cmpint (action.kind, ==, HAZE_OUTGOING_REACTION);
  g_assert_cmpstr (action.target, ==, "5:2001");
  g_assert_cmpstr (action.emoji, ==, "👍");
  g_assert_true (action.remove);
  g_object_unref (message);
}

/* Our message deleted for everyone, named by its token, with no text. */
static void
test_delete_names_our_message (void)
{
  TpMessage *message = sent ("x-delete", "5:2001", NULL);
  HazeOutgoingAction action = haze_outgoing_action (message);

  g_assert_cmpint (action.kind, ==, HAZE_OUTGOING_DELETE);
  g_assert_cmpstr (action.target, ==, "5:2001");
  g_object_unref (message);
}

/* A reaction without its emoji is nothing to send. */
static void
test_reaction_without_emoji_is_refused (void)
{
  TpMessage *message = sent ("x-reaction-to", "5:2001", NULL);

  g_assert_cmpint (haze_outgoing_action (message).kind, ==, HAZE_OUTGOING_INVALID);
  g_object_unref (message);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/outgoing-action/plain-text", test_plain_text_is_sent);
  g_test_add_func ("/outgoing-action/reply", test_reply_names_its_message);
  g_test_add_func ("/outgoing-action/edit", test_edit_supersedes_its_message);
  g_test_add_func ("/outgoing-action/reaction", test_reaction_names_its_message_and_emoji);
  g_test_add_func ("/outgoing-action/delete", test_delete_names_our_message);
  g_test_add_func ("/outgoing-action/reaction-without-emoji",
      test_reaction_without_emoji_is_refused);
  return g_test_run ();
}
