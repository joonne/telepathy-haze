#include <glib.h>

#include "src/message-route.h"

static void
test_remote_sent_is_routed_as_own_message (void)
{
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_SEND | (guint) PURPLE_MESSAGE_REMOTE_SEND),
      ==, HAZE_MESSAGE_ROUTE_REMOTE_SENT);
}

static void
test_local_echo_is_routed_as_echo (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_SEND),
      ==, HAZE_MESSAGE_ROUTE_LOCAL_ECHO);
}

static void
test_received_is_routed_as_received (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_RECV),
      ==, HAZE_MESSAGE_ROUTE_RECEIVED);
}

static void
test_error_is_routed_as_delivery_error (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_ERROR),
      ==, HAZE_MESSAGE_ROUTE_DELIVERY_ERROR);
}

static void
test_system_notice_is_routed_as_notice (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_SYSTEM),
      ==, HAZE_MESSAGE_ROUTE_NOTICE);
}

static void
test_remote_sent_sender_is_self (void)
{
  g_assert_cmpuint (
      haze_message_route_sender (HAZE_MESSAGE_ROUTE_REMOTE_SENT, 1, 7),
      ==, 1);
}

static void
test_received_sender_is_contact (void)
{
  g_assert_cmpuint (
      haze_message_route_sender (HAZE_MESSAGE_ROUTE_RECEIVED, 1, 7),
      ==, 7);
}

static void
test_no_log_notice_is_routed_as_notice (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_NO_LOG),
      ==, HAZE_MESSAGE_ROUTE_NOTICE);
}

static void
test_core_status_chatter_is_ignored (void)
{
  /* libpurple core status chatter, e.g. "%s is now known as %s" */
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_SYSTEM | (guint) PURPLE_MESSAGE_NO_LINKIFY),
      ==, HAZE_MESSAGE_ROUTE_IGNORED);
}

static void
test_error_notice_stays_delivery_error (void)
{
  /* tdlib-purple's getNotificationFlags keeps ERROR|NO_LOG */
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_ERROR | (guint) PURPLE_MESSAGE_NO_LOG),
      ==, HAZE_MESSAGE_ROUTE_DELIVERY_ERROR);
}

static void
test_a_notice_route_is_a_notice (void)
{
  g_assert_true (haze_message_route_is_notice (HAZE_MESSAGE_ROUTE_NOTICE));
}

static void
test_zero_timestamp_has_no_sent_time (void)
{
  /* tdlib-purple passes timestamp 0 for NO_LOG notices */
  g_assert_false (haze_message_has_sent_time (PURPLE_MESSAGE_NO_LOG, 0,
      1700000000));
}

static void
test_past_timestamp_is_sent_time (void)
{
  g_assert_true (haze_message_has_sent_time (PURPLE_MESSAGE_RECV,
      1699999000, 1700000000));
}

static void
test_current_timestamp_is_not_sent_time (void)
{
  g_assert_false (haze_message_has_sent_time (PURPLE_MESSAGE_RECV,
      1700000000, 1700000000));
}

static void
test_notice_sender_is_contact (void)
{
  g_assert_cmpuint (
      haze_message_route_sender (HAZE_MESSAGE_ROUTE_NOTICE, 1, 7),
      ==, 7);
}

static void
test_received_is_no_notice (void)
{
  g_assert_false (haze_message_route_is_notice (HAZE_MESSAGE_ROUTE_RECEIVED));
}

static void
test_own_chat_message_stays_own (void)
{
  /* purple_conv_chat_write adds RECV when the writer is not the chat nick,
   * even to a message the prpl wrote as SEND */
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_SEND | (guint) PURPLE_MESSAGE_RECV),
      ==, HAZE_MESSAGE_ROUTE_LOCAL_ECHO);
}

static void
test_group_notice_is_routed_as_notice (void)
{
  /* purple_conv_chat_write adds RECV to tdlib-purple's notices in groups */
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_SYSTEM | (guint) PURPLE_MESSAGE_RECV),
      ==, HAZE_MESSAGE_ROUTE_NOTICE);
}

static void
test_group_error_is_routed_as_delivery_error (void)
{
  g_assert_cmpint (
      haze_message_route (
          (guint) PURPLE_MESSAGE_ERROR | (guint) PURPLE_MESSAGE_RECV),
      ==, HAZE_MESSAGE_ROUTE_DELIVERY_ERROR);
}

/* A group message's sender-nickname: the member's alias in the chat, else
 * the buddy's, else the name libpurple got the message from */
static void
test_sender_nickname_prefers_the_chat_alias (void)
{
  g_assert_cmpstr (haze_sender_nickname ("alice", "Alice in chat", "Alice"),
      ==, "Alice in chat");
}

static void
test_sender_nickname_falls_back_to_the_buddy_then_who (void)
{
  g_assert_cmpstr (haze_sender_nickname ("alice", "", "Alice"), ==, "Alice");
  g_assert_cmpstr (haze_sender_nickname ("Alice Smith", NULL, NULL),
      ==, "Alice Smith");
}

/* Each message we send gets a token of its own, which the protocol gives
 * back when the peer has read it. */
static void
test_outgoing_token_is_unique_per_send (void)
{
  gchar *first = haze_outgoing_token (1700000000123456, 1);
  gchar *second = haze_outgoing_token (1700000000123456, 2);

  g_assert_cmpstr (first, ==, "haze-1700000000123456-1");
  g_assert_cmpstr (second, !=, first);
  g_free (first);
  g_free (second);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/message-route/own-chat-message",
      test_own_chat_message_stays_own);

  g_test_add_func ("/message-route/group-notice",
      test_group_notice_is_routed_as_notice);

  g_test_add_func ("/message-route/group-error",
      test_group_error_is_routed_as_delivery_error);

  g_test_add_func ("/message-route/sender-nickname/chat-alias",
      test_sender_nickname_prefers_the_chat_alias);

  g_test_add_func ("/message-route/sender-nickname/fallback",
      test_sender_nickname_falls_back_to_the_buddy_then_who);

  g_test_add_func ("/message-route/remote-sent",
      test_remote_sent_is_routed_as_own_message);

  g_test_add_func ("/message-route/local-echo",
      test_local_echo_is_routed_as_echo);

  g_test_add_func ("/message-route/received",
      test_received_is_routed_as_received);

  g_test_add_func ("/message-route/error",
      test_error_is_routed_as_delivery_error);

  g_test_add_func ("/message-route/system",
      test_system_notice_is_routed_as_notice);

  g_test_add_func ("/message-route/sender/remote-sent",
      test_remote_sent_sender_is_self);

  g_test_add_func ("/message-route/sender/received",
      test_received_sender_is_contact);

  g_test_add_func ("/message-route/no-log",
      test_no_log_notice_is_routed_as_notice);

  g_test_add_func ("/message-route/core-chatter",
      test_core_status_chatter_is_ignored);

  g_test_add_func ("/message-route/error-no-log",
      test_error_notice_stays_delivery_error);

  g_test_add_func ("/message-route/silent/notice",
      test_a_notice_route_is_a_notice);

  g_test_add_func ("/message-route/sent-time/zero",
      test_zero_timestamp_has_no_sent_time);

  g_test_add_func ("/message-route/sent-time/past",
      test_past_timestamp_is_sent_time);

  g_test_add_func ("/message-route/sent-time/now",
      test_current_timestamp_is_not_sent_time);

  g_test_add_func ("/message-route/sender/notice",
      test_notice_sender_is_contact);

  g_test_add_func ("/message-route/silent/received",
      test_received_is_no_notice);

  g_test_add_func ("/message-route/outgoing-token",
      test_outgoing_token_is_unique_per_send);

  return g_test_run ();
}
