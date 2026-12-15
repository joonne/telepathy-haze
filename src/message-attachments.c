/*
 * message-attachments.c — files that go with a received message
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-attachments.h"

typedef struct {
  gchar *identifier;
  gchar *content_type;
  GBytes *content;
} HazeAttachment;

static void
attachment_free (gpointer data)
{
  HazeAttachment *attachment = data;

  g_free (attachment->identifier);
  g_free (attachment->content_type);
  g_bytes_unref (attachment->content);
  g_slice_free (HazeAttachment, attachment);
}

GPtrArray *
haze_attachments_new (void)
{
  return g_ptr_array_new_with_free_func (attachment_free);
}

void
haze_attachments_add (GPtrArray *attachments, const gchar *identifier,
    const gchar *content_type, GBytes *content)
{
  HazeAttachment *attachment = g_slice_new (HazeAttachment);

  attachment->identifier = g_strdup (identifier);
  attachment->content_type = g_strdup (content_type);
  attachment->content = g_bytes_ref (content);
  g_ptr_array_add (attachments, attachment);
}

void
haze_message_add_attachments (TpMessage *message, const GPtrArray *attachments)
{
  guint i;

  for (i = 0; i < attachments->len; i++)
    {
      const HazeAttachment *attachment = g_ptr_array_index (attachments, i);
      gsize size;
      gconstpointer bytes = g_bytes_get_data (attachment->content, &size);
      guint part = tp_message_append_part (message);

      tp_message_set_string (message, part, "content-type", attachment->content_type);
      tp_message_set_string (message, part, "identifier", attachment->identifier);
      tp_message_set_bytes (message, part, "content", (guint) size, bytes);
    }
}
