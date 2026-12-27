/*
 * outgoing-action.c — what a message the user sends asks of the protocol
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "outgoing-action.h"

static const gchar *
header_string (TpMessage *message, const gchar *key)
{
  const gchar *value = tp_asv_get_string (tp_message_peek (message, 0), key);

  return tp_str_empty (value) ? NULL : value;
}

HazeOutgoingAction
haze_outgoing_action (TpMessage *message)
{
  HazeOutgoingAction action = { HAZE_OUTGOING_TEXT, NULL, NULL, FALSE };

  if ((action.target = header_string (message, "x-delete")) != NULL)
    action.kind = HAZE_OUTGOING_DELETE;
  else if ((action.target = header_string (message, "x-reaction-to")) != NULL)
    {
      action.emoji = header_string (message, "x-reaction");
      action.remove = tp_asv_get_boolean (tp_message_peek (message, 0),
          "x-reaction-removed", NULL);
      action.kind = action.emoji != NULL
          ? HAZE_OUTGOING_REACTION : HAZE_OUTGOING_INVALID;
    }
  else if ((action.target = header_string (message, "supersedes")) != NULL)
    action.kind = HAZE_OUTGOING_EDIT;
  else if ((action.target = header_string (message, "x-reply-to")) != NULL)
    action.kind = HAZE_OUTGOING_REPLY;
  return action;
}
