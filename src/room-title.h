#ifndef HAZE_ROOM_TITLE_H
#define HAZE_ROOM_TITLE_H
/*
 * room-title.h — the human-readable title of a multi-user chat
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gchar *haze_room_title (const gchar *conversation_title,
    const gchar *room_name);

G_END_DECLS

#endif
