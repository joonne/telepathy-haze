/*
 * message-reaction.c — a reaction as a Telepathy message
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-reaction.h"

void
haze_message_set_reaction (TpMessage *message, const gchar *token,
    const gchar *emoji, const gchar *text)
{
  tp_message_set_uint32 (message, 0, "message-type",
      TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL);
  tp_message_set_string (message, 0, "x-reaction-to", token);
  tp_message_set_string (message, 0, "x-reaction", emoji);
  tp_message_set_boolean (message, 0, "silent", TRUE);
  tp_message_set_string (message, 1, "content-type", "text/plain");
  tp_message_set_string (message, 1, "content", text);
}
