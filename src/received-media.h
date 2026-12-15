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

/* Saves images from purple_imgstore and copies downloaded files into
 * Pictures, Videos, Music and Documents under Telegram in the home folder,
 * and adds each to attachments (haze_attachments_new()) to go with the
 * message. */
HazeMediaSink haze_received_media (GPtrArray *attachments);

G_END_DECLS

#endif
