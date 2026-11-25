#ifndef HAZE_MESSAGE_TOKEN_H
#define HAZE_MESSAGE_TOKEN_H
/*
 * message-token.h — accept message tokens announced by prpls
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gchar *haze_message_token_parse (const gchar *raw);

G_END_DECLS

#endif
