#ifndef HAZE_ROOM_DESCRIPTION_H
#define HAZE_ROOM_DESCRIPTION_H
/*
 * room-description.h — what a multi-user chat is about
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

/* The room's description, for RoomConfig1's Description, from the topic
 * libpurple keeps for the chat (NULL when it has none); never NULL. */
gchar *haze_room_description (const gchar *topic);

G_END_DECLS

#endif
