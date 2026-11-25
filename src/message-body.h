#ifndef HAZE_MESSAGE_BODY_H
#define HAZE_MESSAGE_BODY_H
/*
 * message-body.h — turn libpurple message markup into a Telepathy body
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gchar *haze_markup_replace_images (const gchar *xhtml);

G_END_DECLS

#endif
