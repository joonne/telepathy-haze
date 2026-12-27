#ifndef HAZE_OUTGOING_ACTION_H
#define HAZE_OUTGOING_ACTION_H
/*
 * outgoing-action.h — what a message the user sends asks of the protocol
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <telepathy-glib/telepathy-glib.h>

G_BEGIN_DECLS

typedef enum {
  HAZE_OUTGOING_TEXT,      /* text to send */
  HAZE_OUTGOING_REPLY,     /* text replying to the target */
  HAZE_OUTGOING_EDIT,      /* text superseding our message, the target */
  HAZE_OUTGOING_REACTION,  /* our reaction to the target, no text */
  HAZE_OUTGOING_DELETE,    /* our message, the target, deleted for everyone */
  HAZE_OUTGOING_INVALID,   /* a reaction without its emoji */
} HazeOutgoingKind;

typedef struct {
  HazeOutgoingKind kind;
  /* The token of the message acted on; borrowed from the message. */
  const gchar *target;
  /* A reaction's emoji, the one taken away when remove is set. */
  const gchar *emoji;
  gboolean remove;
} HazeOutgoingAction;

/* What the message asks for: Telepathy's supersedes for an edit, our
 * extension keys for a reply (x-reply-to), a reaction (x-reaction-to,
 * x-reaction, x-reaction-removed) and a delete for everyone (x-delete), as
 * Messages sends them. */
HazeOutgoingAction haze_outgoing_action (TpMessage *message);

G_END_DECLS

#endif
