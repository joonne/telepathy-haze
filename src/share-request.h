#ifndef HAZE_SHARE_REQUEST_H
#define HAZE_SHARE_REQUEST_H
/*
 * share-request.h — what a share from the phone's Share menu asks to send
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

/* A shared file: its descriptor, as an index into the D-Bus message's file
 * descriptors, and its name and content type. */
typedef struct {
  gint32 handle;
  gchar *name;
  gchar *type;
} HazeShareFile;

/* The files in a share configuration (a{sv}) whose "resources" hold maps
 * with "fileDescriptor", "name" and "type", as Sailfish.Share's
 * replaceFileResourcesWithFileDescriptors makes them. Resources without a
 * descriptor are left out; names are reduced to a plain file name. A
 * GPtrArray of HazeShareFile, freed with it. */
GPtrArray *haze_share_files (GVariant *configuration);

/* The largest photo Telegram takes, in bytes. */
#define HAZE_SHARE_LARGEST_PHOTO ((gsize) 10 * 1000 * 1000)

/* Whether a file of this type and size goes to Telegram as a photo. */
gboolean haze_share_is_photo (const gchar *type, gsize size);

/* The message that sends the stored images as photos (tdlib-purple sends
 * each <img id> as one, with the text after it as its caption), the caption
 * on the first; with no images, the caption alone. NULL when there is
 * nothing to send. */
gchar *haze_share_markup (const gchar *caption, const guint *image_ids, guint count);

/* The text that tells of the share in the conversation history: the
 * caption, then a line for each file, such as "[image] view.jpg". */
gchar *haze_share_text (const gchar *caption, const GPtrArray *files);

G_END_DECLS

/* A group chat of the account, as the account page lists it: the room, which
 * names it to Haze and commhistory, and its title. */
typedef struct {
  gchar *room;
  gchar *title;
} HazeGroup;

HazeGroup *haze_group_new (const gchar *room, const gchar *title);
void haze_group_free (gpointer group);

/* By title, ignoring case; an untitled group by its room. */
void haze_groups_sort (GPtrArray *groups);

#endif
