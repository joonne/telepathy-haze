#ifndef HAZE_ROOM_MEMBER_H
#define HAZE_ROOM_MEMBER_H
/*
 * room-member.h — the contact a multi-user chat's member is
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

/* The ID of the member libpurple names `name` in a chat, given the
 * prpl's real name for them (get_cb_real_name), if any. */
const gchar *haze_room_member_id (const gchar *name, const gchar *real_name);

G_END_DECLS

#endif
