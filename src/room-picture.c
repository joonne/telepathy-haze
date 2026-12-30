/*
 * room-picture.c — the picture of a multi-user chat
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "room-picture.h"

const gchar *
haze_room_picture_type (const gchar *extension)
{
  if (g_strcmp0 (extension, "png") == 0)
    return "image/png";
  if (g_strcmp0 (extension, "jpg") == 0)
    return "image/jpeg";
  return "";
}
