/*
 * media-note.c — where received media goes, and the line that tells it
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "media-note.h"

#include <string.h>

static const struct {
  const gchar *prefix;
  HazeMediaKind kind;
} kinds[] = {
  { "image/", HAZE_MEDIA_IMAGE },
  { "video/", HAZE_MEDIA_VIDEO },
  { "audio/", HAZE_MEDIA_AUDIO },
};

HazeMediaKind
haze_media_kind (const gchar *content_type)
{
  gsize i;

  if (content_type == NULL)
    {
      return HAZE_MEDIA_FILE;
    }
  for (i = 0; i < G_N_ELEMENTS (kinds); i++)
    {
      if (strncmp (content_type, kinds[i].prefix, strlen (kinds[i].prefix)) == 0)
        {
          return kinds[i].kind;
        }
    }
  return HAZE_MEDIA_FILE;
}

const gchar *
haze_media_folder (HazeMediaKind kind)
{
  switch (kind)
    {
    case HAZE_MEDIA_IMAGE:
      return "Pictures/Telegram";
    case HAZE_MEDIA_VIDEO:
      return "Videos/Telegram";
    case HAZE_MEDIA_AUDIO:
      return "Music/Telegram";
    case HAZE_MEDIA_FILE:
    default:
      return "Documents/Telegram";
    }
}

const gchar *
haze_media_placeholder (HazeMediaKind kind)
{
  switch (kind)
    {
    case HAZE_MEDIA_IMAGE:
      return "[image]";
    case HAZE_MEDIA_VIDEO:
      return "[video]";
    case HAZE_MEDIA_AUDIO:
      return "[audio]";
    case HAZE_MEDIA_FILE:
    default:
      return "[file]";
    }
}

gchar *
haze_media_note (HazeMediaKind kind, gboolean saved)
{
  if (saved)
    {
      return g_strdup_printf ("%s saved in %s", haze_media_placeholder (kind), haze_media_folder (kind));
    }
  return g_strdup_printf ("%s could not be saved", haze_media_placeholder (kind));
}

static gboolean
starts_with (const guchar *data, gsize size, const gchar *magic, gsize length)
{
  return size >= length && memcmp (data, magic, length) == 0;
}

const gchar *
haze_media_image_type (const guchar *data, gsize size)
{
  if (starts_with (data, size, "\xff\xd8\xff", 3))
    {
      return "image/jpeg";
    }
  if (starts_with (data, size, "\x89PNG\r\n\x1a\n", 8))
    {
      return "image/png";
    }
  if (starts_with (data, size, "GIF8", 4))
    {
      return "image/gif";
    }
  if (starts_with (data, size, "RIFF", 4) && size >= 12 && memcmp (data + 8, "WEBP", 4) == 0)
    {
      return "image/webp";
    }
  return NULL;
}

gchar *
haze_media_unused_path (const gchar *folder, const gchar *name,
    gboolean (*exists) (const gchar *path, gpointer data), gpointer data)
{
  const gchar *dot = strrchr (name, '.');
  gchar *stem = dot != NULL && dot != name ? g_strndup (name, dot - name) : g_strdup (name);
  const gchar *extension = dot != NULL && dot != name ? dot : "";
  gchar *path = g_build_filename (folder, name, NULL);
  guint n;

  for (n = 1; exists (path, data); n++)
    {
      gchar *candidate = g_strdup_printf ("%s-%u%s", stem, n, extension);

      g_free (path);
      path = g_build_filename (folder, candidate, NULL);
      g_free (candidate);
    }

  g_free (stem);
  return path;
}
