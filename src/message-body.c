/*
 * message-body.c — turn libpurple message markup into a Telepathy body
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-body.h"

#include <string.h>

/* Photos and stickers both arrive as <img id=N> (purple_imgstore), so the
 * placeholder must not claim either. The bracket style matches
 * tdlib-purple's own "[photo]" and "[sticker]" in quoted replies. */
static const gchar image_placeholder[] = "[image]";

static gboolean
is_space (gchar c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* Where the attribute value starting at value ends, before end. */
static const gchar *
value_end (const gchar *value, const gchar *end, gchar quote)
{
  const gchar *stop = value;

  while (stop < end && (quote != '\0' ? *stop != quote : !is_space (*stop)))
    {
      stop++;
    }
  return stop;
}

/* The value of the tag's attribute, quoted or not; NULL when it has none. */
static gchar *
attribute (const gchar *tag, const gchar *end, const gchar *name)
{
  gsize length = strlen (name);
  const gchar *at;

  for (at = tag; at + length + 1 < end; at++)
    {
      const gchar *value;
      gchar quote = '\0';

      if (!is_space (at[0]) || g_ascii_strncasecmp (at + 1, name, length) != 0
          || at[1 + length] != '=')
        {
          continue;
        }
      value = at + 2 + length;
      if (*value == '"' || *value == '\'')
        {
          quote = *value;
          value++;
        }
      return g_strndup (value, value_end (value, end, quote) - value);
    }

  return NULL;
}

static const gchar file_scheme[] = "file://";

/* The local path of a file:// URL, or NULL. */
static const gchar *
file_path (const gchar *url)
{
  if (url == NULL || strncmp (url, file_scheme, strlen (file_scheme)) != 0)
    {
      return NULL;
    }
  return url + strlen (file_scheme);
}

static gchar *
image_note (const gchar *tag, const gchar *end, const HazeMediaSink *sink)
{
  gchar *id = attribute (tag, end, "id");
  gchar *src = attribute (tag, end, "src");
  gchar *note = NULL;

  if (sink != NULL && id != NULL)
    {
      note = sink->image ((guint) g_ascii_strtoull (id, NULL, 10), sink->data);
    }
  else if (sink != NULL && file_path (src) != NULL)
    {
      note = sink->file (file_path (src), sink->data);
    }

  g_free (id);
  g_free (src);
  return note != NULL ? note : g_strdup (image_placeholder);
}

/* The </a> that closes a link to a file, or NULL for any other tag. */
static const gchar *
file_link_close (const gchar *tag, const gchar *end, gchar **href)
{
  const gchar *close;

  *href = NULL;
  if (g_ascii_strncasecmp (tag, "<a", 2) != 0 || !is_space (tag[2]))
    {
      return NULL;
    }
  *href = attribute (tag, end, "href");
  if (file_path (*href) == NULL)
    {
      return NULL;
    }
  close = strstr (end, "</a>");
  return close != NULL ? close : strstr (end, "</A>");
}

/* Appends what stands for the tag, and returns where the markup goes on. */
static const gchar *
append_tag (GString *body, const gchar *tag, const gchar *end, const HazeMediaSink *sink)
{
  gchar *href;
  const gchar *close;

  if (g_ascii_strncasecmp (tag, "<img", 4) == 0)
    {
      gchar *note = image_note (tag, end, sink);

      g_string_append (body, note);
      g_free (note);
      return end + 1;
    }

  close = file_link_close (tag, end, &href);
  if (close == NULL)
    {
      g_free (href);
      g_string_append_len (body, tag, end + 1 - tag);
      return end + 1;
    }

  {
    gchar *note = sink != NULL ? sink->file (file_path (href), sink->data) : NULL;

    if (note != NULL)
      {
        g_string_append (body, note);
      }
    else
      {
        g_string_append_len (body, end + 1, close - (end + 1));
      }
    g_free (note);
  }
  g_free (href);
  return close + strlen ("</a>");
}

gchar *
haze_markup_save_media (const gchar *xhtml, const HazeMediaSink *sink)
{
  GString *body = g_string_new (NULL);
  const gchar *rest = xhtml != NULL ? xhtml : "";
  const gchar *tag;

  while ((tag = strchr (rest, '<')) != NULL)
    {
      const gchar *end = strchr (tag, '>');

      if (end == NULL)
        {
          break;
        }
      g_string_append_len (body, rest, tag - rest);
      rest = append_tag (body, tag, end, sink);
    }

  g_string_append (body, rest);
  return g_string_free (body, FALSE);
}

gchar *
haze_markup_replace_images (const gchar *xhtml)
{
  return haze_markup_save_media (xhtml, NULL);
}
