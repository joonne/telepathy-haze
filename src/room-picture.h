#ifndef HAZE_ROOM_PICTURE_H
#define HAZE_ROOM_PICTURE_H
/*
 * room-picture.h — the picture of a multi-user chat
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

/* The MIME type of a picture libpurple stored with this file extension;
 * "" when it is not one Picture1 can name. */
const gchar *haze_room_picture_type (const gchar *extension);

G_END_DECLS

#endif
