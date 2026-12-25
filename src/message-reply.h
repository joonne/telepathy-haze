#ifndef HAZE_MESSAGE_REPLY_H
#define HAZE_MESSAGE_REPLY_H
/*
 * message-reply.h — what a received reply replies to
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <telepathy-glib/telepathy-glib.h>

G_BEGIN_DECLS

/* The message a reply replies to, as a prpl announces it: its token, its
 * sender (NULL for ours) and the text the reply quotes. */
typedef struct {
    gchar *token;
    gchar *sender;
    gchar *text;
} HazeReplyLink;

HazeReplyLink *haze_reply_link_new (const gchar *token, const gchar *sender,
    const gchar *text);
void haze_reply_link_free (HazeReplyLink *reply);

void haze_message_set_reply (TpMessage *message, const HazeReplyLink *reply);

G_END_DECLS

#endif
