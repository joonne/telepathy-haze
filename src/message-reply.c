/*
 * message-reply.c — what a received reply replies to
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-reply.h"
#include "message-token.h"

/* NULL unless @token is a usable message-token, as for the messages a prpl
 * names: the NULL that ends its scope is no reply. */
HazeReplyLink *
haze_reply_link_new (const gchar *token, const gchar *sender,
    const gchar *text)
{
  gchar *parsed = haze_message_token_parse (token);
  HazeReplyLink *reply;

  if (parsed == NULL)
    return NULL;

  reply = g_new0 (HazeReplyLink, 1);
  reply->token = parsed;
  reply->sender = (sender != NULL && sender[0] != '\0') ? g_strdup (sender) : NULL;
  reply->text = g_strdup (text != NULL ? text : "");
  return reply;
}

void
haze_reply_link_free (HazeReplyLink *reply)
{
  if (reply == NULL)
    return;

  g_free (reply->token);
  g_free (reply->sender);
  g_free (reply->text);
  g_free (reply);
}

/* The keys telepathy-signal uses too; commhistoryd keeps them on the
 * message, for the UI to draw the quote. No sender is ours. */
void
haze_message_set_reply (TpMessage *message, const HazeReplyLink *reply)
{
  if (reply == NULL)
    return;

  tp_message_set_string (message, 0, "x-reply-to", reply->token);
  if (reply->sender != NULL)
    tp_message_set_string (message, 0, "x-reply-to-sender", reply->sender);
  tp_message_set_string (message, 0, "x-reply-to-text", reply->text);
}
