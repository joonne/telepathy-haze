#ifndef HAZE_MESSAGE_REACTION_H
#define HAZE_MESSAGE_REACTION_H
/*
 * message-reaction.h — a reaction as a Telepathy message
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <telepathy-glib/telepathy-glib.h>

G_BEGIN_DECLS

/* Makes the message, a header and a body, a reaction to the message with this
 * token, or the sender taking theirs away (an empty emoji): commhistoryd keeps
 * it on that message. The Telepathy spec has no reaction keys; x-reaction-to
 * and x-reaction are ours. The text is a silent line telling of it. */
void haze_message_set_reaction (TpMessage *message, const gchar *token,
    const gchar *emoji, const gchar *text);

G_END_DECLS

#endif
