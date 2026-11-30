#ifndef HAZE_SHARE_SERVICE_H
#define HAZE_SHARE_SERVICE_H
/*
 * share-service.h — send files from the phone's Share menu
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

/* Offers io.github.sailfish_telepathy.Haze.Share.ShareFiles on the session
 * bus, under the name io.github.sailfish_telepathy.Haze, and clears files
 * left over from earlier shares. Call once libpurple is up. */
void haze_share_service_start (void);

G_END_DECLS

#endif
