/*
 * room-description.c — what a multi-user chat is about
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "room-description.h"

gchar *
haze_room_description (const gchar *topic)
{
  return g_strdup (topic != NULL ? topic : "");
}
