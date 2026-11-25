/*
 * message-token.c — accept message tokens announced by prpls
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-token.h"

#include <string.h>

enum { MAX_TOKEN_LENGTH = 128 };

static gboolean
is_graphic_ascii (const gchar *text)
{
  const gchar *c;

  for (c = text; *c != '\0'; c++)
    {
      if (!g_ascii_isgraph (*c))
        {
          return FALSE;
        }
    }

  return TRUE;
}

/* Tokens are opaque ids such as tdlib-purple's "<chat_id>:<message_id>",
 * never text, so anything that could carry text is refused. */
static gboolean
is_valid_token (const gchar *raw)
{
  return raw != NULL && *raw != '\0' && strlen (raw) <= MAX_TOKEN_LENGTH
      && is_graphic_ascii (raw);
}

/* Returns a copy of @raw if it is a usable Telepathy message-token, or
 * NULL (also for the NULL that ends a prpl's token scope). */
gchar *
haze_message_token_parse (const gchar *raw)
{
  return is_valid_token (raw) ? g_strdup (raw) : NULL;
}
