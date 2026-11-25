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
test_system_notice_is_ignored (void)
{
  g_assert_cmpint (haze_message_route (PURPLE_MESSAGE_SYSTEM),
      ==, HAZE_MESSAGE_ROUTE_IGNORED);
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

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/message-route/remote-sent",
      test_remote_sent_is_routed_as_own_message);

  g_test_add_func ("/message-route/local-echo",
      test_local_echo_is_routed_as_echo);

  g_test_add_func ("/message-route/received",
      test_received_is_routed_as_received);

  g_test_add_func ("/message-route/error",
      test_error_is_routed_as_delivery_error);

  g_test_add_func ("/message-route/system",
      test_system_notice_is_ignored);

  g_test_add_func ("/message-route/sender/remote-sent",
      test_remote_sent_sender_is_self);

  g_test_add_func ("/message-route/sender/received",
      test_received_sender_is_contact);

  return g_test_run ();
}
