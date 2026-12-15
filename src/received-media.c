/*
 * received-media.c — save received media where the phone's apps look
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "received-media.h"

#include <gio/gio.h>
#include <glib/gstdio.h>
#include <libpurple/imgstore.h>

#include "media-note.h"

static gboolean
path_exists (const gchar *path, gpointer data)
{
  (void) data;
  return g_file_test (path, G_FILE_TEST_EXISTS);
}

/* The folder for the kind, made if missing. Never logged: file names can
 * say what a message is about. */
static gchar *
folder_for (HazeMediaKind kind)
{
  gchar *folder = g_build_filename (g_get_home_dir (), haze_media_folder (kind), NULL);

  if (g_mkdir_with_parents (folder, 0755) != 0)
    {
      g_free (folder);
      return NULL;
    }
  return folder;
}

/* The photo or sticker goes with its message; a photo is also saved in
 * Pictures. */
static gchar *
save_image (guint id, gpointer data)
{
  PurpleStoredImage *image = purple_imgstore_find_by_id ((int) id);
  const gchar *type;
  const gchar *extension;
  gchar *folder;
  gchar *name;
  gchar *path;
  gboolean saved;
  GBytes *content;

  if (image == NULL)
    {
      return NULL;
    }
  type = haze_media_image_type (purple_imgstore_get_data (image),
      purple_imgstore_get_size (image));
  if (type == NULL)
    {
      return NULL;
    }

  extension = g_str_equal (type, "image/png") ? "png"
      : g_str_equal (type, "image/gif") ? "gif"
      : g_str_equal (type, "image/webp") ? "webp" : "jpg";
  name = g_strdup_printf ("telegram-%" G_GINT64_FORMAT "-%u.%s",
      g_get_real_time () / G_USEC_PER_SEC, id, extension);
  content = g_bytes_new (purple_imgstore_get_data (image),
      purple_imgstore_get_size (image));
  haze_attachments_add (data, name, type, content);
  g_bytes_unref (content);

  /* Telegram stickers are WebP: kept out of the photo album. */
  if (g_str_equal (type, "image/webp"))
    {
      g_free (name);
      return g_strdup ("[sticker]");
    }
  folder = folder_for (HAZE_MEDIA_IMAGE);
  if (folder == NULL)
    {
      g_free (name);
      return NULL;
    }

  path = haze_media_unused_path (folder, name, path_exists, NULL);
  saved = g_file_set_contents (path, purple_imgstore_get_data (image),
      (gssize) purple_imgstore_get_size (image), NULL);

  g_free (path);
  g_free (name);
  g_free (folder);
  return haze_media_note (HAZE_MEDIA_IMAGE, saved);
}

static void
attach_file (GPtrArray *attachments, const gchar *path, const gchar *name,
    const gchar *mime_type)
{
  gchar *contents;
  gsize size;
  GBytes *content;

  if (!g_file_get_contents (path, &contents, &size, NULL))
    {
      return;
    }
  content = g_bytes_new_take (contents, size);
  haze_attachments_add (attachments, name, mime_type, content);
  g_bytes_unref (content);
}

/* The file goes with its message, and is copied where the phone's apps for
 * its kind look. */
static gchar *
save_file (const gchar *path, gpointer data)
{
  gchar *content_type = g_content_type_guess (path, NULL, 0, NULL);
  gchar *mime_type = g_content_type_get_mime_type (content_type);
  HazeMediaKind kind = haze_media_kind (mime_type);
  gchar *folder = folder_for (kind);
  gchar *name = g_path_get_basename (path);
  gboolean saved = FALSE;

  if (g_file_test (path, G_FILE_TEST_IS_REGULAR))
    {
      attach_file (data, path, name, mime_type);
    }
  if (folder != NULL && g_file_test (path, G_FILE_TEST_IS_REGULAR))
    {
      gchar *target_path = haze_media_unused_path (folder, name, path_exists, NULL);
      GFile *source = g_file_new_for_path (path);
      GFile *target = g_file_new_for_path (target_path);

      saved = g_file_copy (source, target, G_FILE_COPY_NONE, NULL, NULL, NULL, NULL);
      g_object_unref (target);
      g_object_unref (source);
      g_free (target_path);
    }

  g_free (name);
  g_free (folder);
  g_free (mime_type);
  g_free (content_type);
  return haze_media_note (kind, saved);
}

HazeMediaSink
haze_received_media (GPtrArray *attachments)
{
  HazeMediaSink sink = { save_image, save_file, attachments };

  return sink;
}
