#ifndef HAZE_MESSAGE_BODY_H
#define HAZE_MESSAGE_BODY_H
/*
 * message-body.h — turn libpurple message markup into a Telepathy body
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gchar *haze_markup_replace_images (const gchar *xhtml);

/* Saves received media where the phone's apps look. Each function returns
 * the line that stands for the media, or NULL when it was not saved. */
typedef struct {
  /* An image in purple_imgstore, from <img id=N>. */
  gchar *(*image) (guint id, gpointer data);
  /* A downloaded file, from <img src="file://"> or <a href="file://">. */
  gchar *(*file) (const gchar *path, gpointer data);
  gpointer data;
} HazeMediaSink;

/* Replaces the media in the markup with the sink's lines. Media the sink
 * did not save, or all media without a sink, stays as "[image]" or the
 * link's text. */
gchar *haze_markup_save_media (const gchar *xhtml, const HazeMediaSink *sink);

G_END_DECLS

#endif
