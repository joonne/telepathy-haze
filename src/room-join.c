/*
 * room-join.c — when a multi-user chat must be joined through the prpl
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "room-join.h"

gboolean
haze_room_needs_join (gboolean has_conversation, gboolean has_left)
{
  return !has_conversation || has_left;
}
