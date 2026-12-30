/*
 * member-role.c — a multi-user chat member's role
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "member-role.h"

guint
haze_member_role (PurpleConvChatBuddyFlags flags)
{
  if (flags & PURPLE_CBFLAGS_FOUNDER)
    return 2;
  if (flags & PURPLE_CBFLAGS_OP)
    return 1;
  return 0;
}
