/*
 * message-route.c — decide what a libpurple message means for Telepathy
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-route.h"

#include <telepathy-glib/util.h>

static gboolean
has_flag (guint flags,
          PurpleMessageFlags flag)
{
  return (flags & (guint) flag) != 0;
}

/* tdlib-purple writes its notices with SYSTEM or NO_LOG alone (see its
 * getNotificationFlags). libpurple core adds NO_LINKIFY to its own status
 * chatter ("X is now known as Y", room joins and parts). */
static gboolean
is_prpl_notice (guint flags)
{
  return (has_flag (flags, PURPLE_MESSAGE_SYSTEM)
          || has_flag (flags, PURPLE_MESSAGE_NO_LOG))
      && !has_flag (flags, PURPLE_MESSAGE_NO_LINKIFY);
}

HazeMessageRoute
haze_message_route (guint flags)
{
  /* RECV last: purple_conv_chat_write adds it to whatever a prpl writes in
   * a chat when the writer is not the chat nick, own messages, errors and
   * notices included */
  if (has_flag (flags, PURPLE_MESSAGE_SEND))
    {
      return has_flag (flags, PURPLE_MESSAGE_REMOTE_SEND)
          ? HAZE_MESSAGE_ROUTE_REMOTE_SENT
          : HAZE_MESSAGE_ROUTE_LOCAL_ECHO;
    }

  if (has_flag (flags, PURPLE_MESSAGE_ERROR))
    {
      return HAZE_MESSAGE_ROUTE_DELIVERY_ERROR;
    }

  if (is_prpl_notice (flags))
    {
      return HAZE_MESSAGE_ROUTE_NOTICE;
    }

  if (has_flag (flags, PURPLE_MESSAGE_RECV))
    {
      return HAZE_MESSAGE_ROUTE_RECEIVED;
    }

  return HAZE_MESSAGE_ROUTE_IGNORED;
}

guint
haze_message_route_sender (HazeMessageRoute route,
                           guint self_handle,
                           guint contact_handle)
{
  return (route == HAZE_MESSAGE_ROUTE_REMOTE_SENT)
      ? self_handle
      : contact_handle;
}

gboolean
haze_message_route_is_silent (HazeMessageRoute route)
{
  return route == HAZE_MESSAGE_ROUTE_NOTICE;
}

/* Upstream Haze also treats any mtime other than "now" as a sent time
 * (FIXME there: prpl-jabber or its test is broken). A zero mtime, as
 * tdlib-purple uses for NO_LOG notices, means unknown: never 1970. */
gboolean
haze_message_has_sent_time (guint flags,
                            time_t mtime,
                            time_t now)
{
  return mtime > 0
      && (has_flag (flags, PURPLE_MESSAGE_DELAYED) || mtime != now);
}

gchar *
haze_outgoing_token (gint64 now, guint serial)
{
  return g_strdup_printf ("haze-%" G_GINT64_FORMAT "-%u", now, serial);
}

const gchar *
haze_sender_nickname (const gchar *who,
                      const gchar *chat_alias,
                      const gchar *buddy_alias)
{
  if (!tp_str_empty (chat_alias))
    {
      return chat_alias;
    }

  if (!tp_str_empty (buddy_alias))
    {
      return buddy_alias;
    }

  return who;
}
