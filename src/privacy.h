#ifndef HAZE_PRIVACY_H
#define HAZE_PRIVACY_H
/*
 * privacy.h — keep message contents and secrets out of debug output
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <libpurple/conversation.h>

G_BEGIN_DECLS

typedef enum {
    HAZE_PURPLE_DEBUG_DROP,
    HAZE_PURPLE_DEBUG_SENDER,
    HAZE_PURPLE_DEBUG_LOG,
} HazePurpleDebugDestination;

HazePurpleDebugDestination haze_purple_debug_destination (
    gboolean log_purple, gboolean sender_enabled);

/* flags: a bitwise OR of PurpleMessageFlags */
gchar *haze_message_summary (const gchar *text, guint flags);

G_END_DECLS

#endif
