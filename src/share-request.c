/*
 * share-request.c — what a share from the phone's Share menu asks to send
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "share-request.h"

#include <string.h>

#include "media-note.h"

static void
share_file_free (gpointer data)
{
  HazeShareFile *file = data;

  g_free (file->name);
  g_free (file->type);
  g_free (file);
}

/* The last part of the name, never empty, "." or "..". */
static gchar *
plain_name (const gchar *name)
{
  gchar *base = g_path_get_basename (name != NULL ? name : "");

  if (base[0] == '\0' || strcmp (base, ".") == 0 || strcmp (base, "..") == 0
      || strcmp (base, G_DIR_SEPARATOR_S) == 0)
    {
      g_free (base);
      return g_strdup ("file");
    }
  return base;
}

static HazeShareFile *
share_file_from (GVariant *resource)
{
  GVariant *map = g_variant_get_variant (resource);
  HazeShareFile *file = NULL;
  gint32 handle = 0;
  const gchar *name = NULL;
  const gchar *type = NULL;

  if (g_variant_is_of_type (map, G_VARIANT_TYPE_VARDICT)
      && g_variant_lookup (map, "fileDescriptor", "h", &handle))
    {
      g_variant_lookup (map, "name", "&s", &name);
      g_variant_lookup (map, "type", "&s", &type);
      file = g_new0 (HazeShareFile, 1);
      file->handle = handle;
      file->name = plain_name (name);
      file->type = g_strdup (type != NULL ? type : "application/octet-stream");
    }
  g_variant_unref (map);
  return file;
}

GPtrArray *
haze_share_files (GVariant *configuration)
{
  GPtrArray *files = g_ptr_array_new_with_free_func (share_file_free);
  GVariant *resources = g_variant_lookup_value (configuration, "resources", G_VARIANT_TYPE ("av"));
  GVariantIter iter;
  GVariant *resource;

  if (resources == NULL)
    {
      return files;
    }
  g_variant_iter_init (&iter, resources);
  while ((resource = g_variant_iter_next_value (&iter)) != NULL)
    {
      HazeShareFile *file = share_file_from (resource);

      if (file != NULL)
        {
          g_ptr_array_add (files, file);
        }
      g_variant_unref (resource);
    }
  g_variant_unref (resources);
  return files;
}

gboolean
haze_share_is_photo (const gchar *type, gsize size)
{
  return (g_strcmp0 (type, "image/jpeg") == 0 || g_strcmp0 (type, "image/png") == 0)
      && size <= HAZE_SHARE_LARGEST_PHOTO;
}

/* The caption as libpurple markup: escaped, with its line breaks kept. */
static gchar *
caption_markup (const gchar *caption)
{
  gchar *escaped = g_markup_escape_text (caption, -1);
  gchar **lines = g_strsplit (escaped, "\n", -1);
  gchar *markup = g_strjoinv ("<br>", lines);

  g_strfreev (lines);
  g_free (escaped);
  return markup;
}

gchar *
haze_share_markup (const gchar *caption, const guint *image_ids, guint count)
{
  gchar *text = caption != NULL ? caption_markup (caption) : g_strdup ("");
  GString *markup;

  if (count == 0)
    {
      if (text[0] == '\0')
        {
          g_free (text);
          return NULL;
        }
      return text;
    }
  markup = g_string_new (NULL);
  for (guint i = 0; i < count; i++)
    {
      g_string_append_printf (markup, "<img id=\"%u\">", image_ids[i]);
      if (i == 0)
        {
          g_string_append (markup, text);
        }
    }
  g_free (text);
  return g_string_free (markup, FALSE);
}

static const gchar *
kind_label (HazeMediaKind kind)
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
haze_share_text (const gchar *caption, const GPtrArray *files)
{
  GString *text = g_string_new (caption != NULL ? caption : "");

  for (guint i = 0; i < files->len; i++)
    {
      const HazeShareFile *file = g_ptr_array_index (files, i);

      if (text->len > 0)
        {
          g_string_append_c (text, '\n');
        }
      g_string_append_printf (text, "%s %s", kind_label (haze_media_kind (file->type)), file->name);
    }
  return g_string_free (text, FALSE);
}

HazeGroup *
haze_group_new (const gchar *room, const gchar *title)
{
  HazeGroup *group = g_new0 (HazeGroup, 1);

  group->room = g_strdup (room);
  group->title = g_strdup (title != NULL ? title : "");
  return group;
}

void
haze_group_free (gpointer data)
{
  HazeGroup *group = data;

  g_free (group->room);
  g_free (group->title);
  g_free (group);
}

static const gchar *
group_label (const HazeGroup *group)
{
  return group->title[0] != '\0' ? group->title : group->room;
}

static gint
compare_groups (gconstpointer a, gconstpointer b)
{
  const HazeGroup *first = *(HazeGroup * const *) a;
  const HazeGroup *second = *(HazeGroup * const *) b;
  gchar *one = g_utf8_casefold (group_label (first), -1);
  gchar *other = g_utf8_casefold (group_label (second), -1);
  gint order = g_utf8_collate (one, other);

  g_free (one);
  g_free (other);
  return order;
}

void
haze_groups_sort (GPtrArray *groups)
{
  g_ptr_array_sort (groups, compare_groups);
}
