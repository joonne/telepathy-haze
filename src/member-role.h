#ifndef HAZE_MEMBER_ROLE_H
#define HAZE_MEMBER_ROLE_H
/*
 * member-role.h — a multi-user chat member's role
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>
#include <conversation.h>

G_BEGIN_DECLS

/* A room member's Member_Role in MemberRoles1, from their chat buddy flags. */
guint haze_member_role (PurpleConvChatBuddyFlags flags);

G_END_DECLS

#endif
