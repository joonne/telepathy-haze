#ifndef HAZE_MESSAGE_ROUTE_H
#define HAZE_MESSAGE_ROUTE_H
/*
 * message-route.h — decide what a libpurple message means for Telepathy
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <libpurple/conversation.h>

G_BEGIN_DECLS

typedef enum {
    HAZE_MESSAGE_ROUTE_RECEIVED,       /* from the remote contact */
    HAZE_MESSAGE_ROUTE_REMOTE_SENT,    /* sent by us from another device */
    HAZE_MESSAGE_ROUTE_LOCAL_ECHO,     /* sent by us via Telepathy */
    HAZE_MESSAGE_ROUTE_DELIVERY_ERROR, /* sending failed */
    HAZE_MESSAGE_ROUTE_NOTICE,         /* prpl notice (call, poll, error...) */
    HAZE_MESSAGE_ROUTE_IGNORED,
} HazeMessageRoute;

/* flags: a bitwise OR of PurpleMessageFlags */
HazeMessageRoute haze_message_route (guint flags);

gboolean haze_message_has_sent_time (guint flags, time_t mtime, time_t now);

/* The name to give as a message's sender-nickname: the member's alias in the
 * chat, else the buddy's alias, else who. Each may be NULL or empty. */
const gchar *haze_sender_nickname (const gchar *who, const gchar *chat_alias,
    const gchar *buddy_alias);

/* The token for a message we send: unique per send, given back by the
 * protocol when the peer has read the message (tdlib-purple's
 * "message-read"). now is in microseconds; free with g_free (). */
gchar *haze_outgoing_token (gint64 now, guint serial);

gboolean haze_message_route_is_silent (HazeMessageRoute route);

guint haze_message_route_sender (HazeMessageRoute route, guint self_handle,
    guint contact_handle);

G_END_DECLS

#endif
