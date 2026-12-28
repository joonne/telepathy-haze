/*
 * room-member.c — the contact a multi-user chat's member is
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "room-member.h"

const gchar *
haze_room_member_id (const gchar *name, const gchar *real_name)
{
  return real_name != NULL && *real_name != '\0' ? real_name : name;
}
