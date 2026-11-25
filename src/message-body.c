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

static const gchar *
find_image_tag (const gchar *markup)
{
  const gchar *tag;

  for (tag = strchr (markup, '<'); tag != NULL; tag = strchr (tag + 1, '<'))
    {
      if (g_ascii_strncasecmp (tag, "<img", 4) == 0)
        {
          return tag;
        }
    }

  return NULL;
}

gchar *
haze_markup_replace_images (const gchar *xhtml)
{
  GString *body = g_string_new (NULL);
  const gchar *rest = xhtml != NULL ? xhtml : "";
  const gchar *tag;

  while ((tag = find_image_tag (rest)) != NULL)
    {
      const gchar *end = strchr (tag, '>');

      if (end == NULL)
        {
          break;
        }

      g_string_append_len (body, rest, tag - rest);
      g_string_append (body, image_placeholder);
      rest = end + 1;
    }

  g_string_append (body, rest);
  return g_string_free (body, FALSE);
}
