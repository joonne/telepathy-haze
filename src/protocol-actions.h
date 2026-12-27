#ifndef HAZE_PROTOCOL_ACTIONS_H
#define HAZE_PROTOCOL_ACTIONS_H
/*
 * protocol-actions.h — reactions, edits and replies asked of the protocol
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <libpurple/account.h>
#include <telepathy-glib/telepathy-glib.h>

#include "outgoing-action.h"

G_BEGIN_DECLS

/* A new token for a message we send, unique to this connection manager. */
gchar *haze_protocol_new_token (void);

/* Whether the message is an action the protocol does in place of sending
 * text: a reaction, an edit, or a delete for everyone. */
gboolean haze_protocol_acts_on (const HazeOutgoingAction *action);

/* Asks the protocol for the reaction, the edit (with its new text) or the
 * delete for everyone, by its signals "send-reaction", "edit-message" and
 * "delete-message"; FALSE with the error when it takes no such action (the
 * history then keeps the message). The token names what was sent. */
gboolean haze_protocol_act (PurpleAccount *account,
    const HazeOutgoingAction *action, const gchar *text, gchar **token,
    GError **error);

/* Tells the protocol that the text about to be sent replies to the message
 * with this token ("outgoing-reply-to"); one that does not know the signal
 * sends the text alone. */
void haze_protocol_reply_to (PurpleAccount *account, const gchar *target);

G_END_DECLS

#endif
