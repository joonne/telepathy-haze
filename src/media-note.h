#ifndef HAZE_MEDIA_NOTE_H
#define HAZE_MEDIA_NOTE_H
/*
 * media-note.h — where received media goes, and the line that tells it
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

typedef enum {
  HAZE_MEDIA_IMAGE,
  HAZE_MEDIA_VIDEO,
  HAZE_MEDIA_AUDIO,
  HAZE_MEDIA_FILE,
} HazeMediaKind;

/* The kind of a content type; anything unknown is a file. */
HazeMediaKind haze_media_kind (const gchar *content_type);

/* Where the phone's own apps show this kind, under the home folder. */
const gchar *haze_media_folder (HazeMediaKind kind);

/* The line that stands for media of this kind: "[image]" and so on. */
const gchar *haze_media_placeholder (HazeMediaKind kind);

/* The message's line for the media: where it was saved, or that it was
 * not. */
gchar *haze_media_note (HazeMediaKind kind, gboolean saved);

/* The type of an image from its first bytes: purple_imgstore keeps no
 * type. NULL when it is none it knows. */
const gchar *haze_media_image_type (const guchar *data, gsize size);

/* The path in the folder for the name that no file has yet: "a.jpg", then
 * "a-1.jpg", "a-2.jpg" and so on. */
gchar *haze_media_unused_path (const gchar *folder, const gchar *name,
    gboolean (*exists) (const gchar *path, gpointer data), gpointer data);

G_END_DECLS

#endif
