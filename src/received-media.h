#ifndef HAZE_RECEIVED_MEDIA_H
#define HAZE_RECEIVED_MEDIA_H
/*
 * received-media.h — save received media where the phone's apps look
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-attachments.h"
#include "message-body.h"

G_BEGIN_DECLS

/* Adds images from purple_imgstore and downloaded files to attachments
 * (haze_attachments_new()) to go with the message. With save_to_gallery,
 * each is also saved into Pictures, Videos, Music and Documents under
 * Telegram in the home folder; without, the message's line names its kind
 * alone. */
HazeMediaSink haze_received_media (GPtrArray *attachments,
    gboolean save_to_gallery);

/* The connection parameter saying whether received media are saved to the
 * gallery, for any protocol. */
#define HAZE_SAVE_TO_GALLERY "save-to-gallery"

/* Whether the parameters save received media to the gallery: on unless
 * HAZE_SAVE_TO_GALLERY says not. */
gboolean haze_save_to_gallery (GHashTable *params);

G_END_DECLS

#endif
