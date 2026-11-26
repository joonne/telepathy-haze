/*
 * room-title.c — the human-readable title of a multi-user chat
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "room-title.h"

gchar *
haze_room_title (const gchar *conversation_title,
    const gchar *room_name)
{
  if (conversation_title == NULL
      || g_strcmp0 (conversation_title, room_name) == 0)
    {
      return g_strdup ("");
    }
  return g_strdup (conversation_title);
}
