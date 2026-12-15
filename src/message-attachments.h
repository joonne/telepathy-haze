#ifndef HAZE_MESSAGE_ATTACHMENTS_H
#define HAZE_MESSAGE_ATTACHMENTS_H
/*
 * message-attachments.h — files that go with a received message
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>
#include <telepathy-glib/message.h>

G_BEGIN_DECLS

/* A list of files received with a message, for haze_attachments_add(). */
GPtrArray *haze_attachments_new (void);

/* Adds a file: its name, MIME type and contents. */
void haze_attachments_add (GPtrArray *attachments, const gchar *identifier,
    const gchar *content_type, GBytes *content);

/* Appends each file to the message as a part of its own, as Telepathy's
 * Messages interface has it: content-type, identifier and the bytes as
 * content. commhistoryd keeps them with the message. */
void haze_message_add_attachments (TpMessage *message, const GPtrArray *attachments);

G_END_DECLS

#endif
