#ifndef HAZE_ROOM_JOIN_H
#define HAZE_ROOM_JOIN_H
/*
 * room-join.h — when a multi-user chat must be joined through the prpl
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gboolean haze_room_needs_join (gboolean has_conversation, gboolean has_left);

G_END_DECLS

#endif
