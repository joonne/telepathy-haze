/*
 * privacy.c — keep message contents and secrets out of debug output
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "privacy.h"

#include <string.h>

gchar *
haze_message_summary (const gchar *text,
                      PurpleMessageFlags flags)
{
  return g_strdup_printf ("%" G_GSIZE_FORMAT "-byte message, flags 0x%x",
      text != NULL ? strlen (text) : 0, (guint) flags);
}

HazePurpleDebugDestination
haze_purple_debug_destination (gboolean log_purple,
                               gboolean sender_enabled)
{
  if (log_purple)
    return HAZE_PURPLE_DEBUG_LOG;

  return sender_enabled ? HAZE_PURPLE_DEBUG_SENDER : HAZE_PURPLE_DEBUG_DROP;
}
