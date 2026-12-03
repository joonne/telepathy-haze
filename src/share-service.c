/*
 * share-service.c — send files from the phone's Share menu
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 *
 * The share page (sailfish-share) hands the files over as descriptors.
 * tdlib-purple uploads from paths, so each file is copied into a private
 * folder first: images go out as photos through purple_imgstore, other
 * files as documents through libpurple's file sending. The page has already
 * put the message in the conversation history, as Messages does; MessageSent
 * names that event, so that commhistoryd stores no second one.
 */

#include "config.h"

#include "share-service.h"
#include "read-service.h"

#include <string.h>
#include <unistd.h>

#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <gio/gunixinputstream.h>
#include <glib/gstdio.h>

#include <libpurple/account.h>
#include <libpurple/blist.h>
#include <libpurple/conversation.h>
#include <libpurple/ft.h>
#include <libpurple/imgstore.h>
#include <libpurple/prpl.h>
#include <libpurple/server.h>

#include <telepathy-glib/telepathy-glib.h>
#include <telepathy-glib/svc-channel.h>

#include "connection.h"
#include "debug.h"
#include "im-channel-factory.h"
#include "media-note.h"
#include "mu-channel-manager.h"
#include "share-request.h"

#define SHARE_NAME "io.github.sailfish_telepathy.Haze"
#define SHARE_PATH "/io/github/sailfish_telepathy/Haze"
#define SHARE_INTERFACE "io.github.sailfish_telepathy.Haze.Share"

/* Telegram's own limit for a file. */
#define LARGEST_SHARE ((goffset) 2000 * 1000 * 1000)

static const gchar share_xml[] =
  "<node>"
  "  <interface name='" SHARE_INTERFACE "'>"
  "    <method name='ShareFiles'>"
  "      <arg type='s' name='account' direction='in'/>"
  "      <arg type='s' name='chat' direction='in'/>"
  "      <arg type='a{sv}' name='configuration' direction='in'/>"
  "      <arg type='s' name='caption' direction='in'/>"
  "      <arg type='i' name='eventId' direction='in'/>"
  "      <arg type='b' name='sent' direction='out'/>"
  "    </method>"
  "    <method name='ListGroups'>"
  "      <arg type='s' name='account' direction='in'/>"
  "      <arg type='a(ss)' name='groups' direction='out'/>"
  "    </method>"
  "  </interface>"
  "</node>";

/* Where shared files wait for their upload. */
static gchar *
share_folder (void)
{
  return g_build_filename (g_get_user_cache_dir (), "telepathy-haze", "share", NULL);
}

static gboolean
in_share_folder (const gchar *path)
{
  gchar *folder = share_folder ();
  gchar *parent = g_path_get_dirname (path);
  gchar *grandparent = g_path_get_dirname (parent);
  gboolean inside = g_strcmp0 (grandparent, folder) == 0;

  g_free (grandparent);
  g_free (parent);
  g_free (folder);
  return inside;
}

/* Removes a shared file and the folder made for it. */
static void
remove_shared (const gchar *path)
{
  gchar *parent = g_path_get_dirname (path);

  g_unlink (path);
  g_rmdir (parent);
  g_free (parent);
}

static void
remove_tree (const gchar *path)
{
  GDir *dir = g_dir_open (path, 0, NULL);
  const gchar *name;

  if (dir != NULL)
    {
      while ((name = g_dir_read_name (dir)) != NULL)
        {
          gchar *child = g_build_filename (path, name, NULL);

          remove_tree (child);
          g_free (child);
        }
      g_dir_close (dir);
    }
  g_remove (path);
}

/* Copies the descriptor's file into a folder of its own, under its plain
 * name: tdlib-purple names the document after it. */
static gchar *
copy_shared (gint fd, const gchar *name, goffset *size)
{
  gchar *folder = share_folder ();
  gchar *template = g_build_filename (folder, "XXXXXX", NULL);
  gchar *path = NULL;
  GInputStream *input = NULL;
  GFile *file = NULL;
  GFileOutputStream *output = NULL;
  gssize copied;

  if (g_mkdir_with_parents (folder, 0700) != 0 || g_mkdtemp_full (template, 0700) == NULL)
    goto out;
  path = g_build_filename (template, name, NULL);
  input = g_unix_input_stream_new (fd, FALSE);
  file = g_file_new_for_path (path);
  output = g_file_create (file, G_FILE_CREATE_PRIVATE, NULL, NULL);
  if (output == NULL)
    {
      g_rmdir (template);
      g_free (path);
      path = NULL;
      goto out;
    }
  copied = g_output_stream_splice (G_OUTPUT_STREAM (output), input,
      G_OUTPUT_STREAM_SPLICE_CLOSE_TARGET, NULL, NULL);
  if (copied < 0 || copied > LARGEST_SHARE)
    {
      remove_shared (path);
      g_free (path);
      path = NULL;
      goto out;
    }
  *size = copied;

out:
  if (output != NULL)
    g_object_unref (output);
  if (file != NULL)
    g_object_unref (file);
  if (input != NULL)
    g_object_unref (input);
  g_free (template);
  g_free (folder);
  return path;
}

/* Stores an image for an <img id>; tdlib-purple uploads it from its own
 * copy, so the shared file goes at once. 0 when it could not. */
static guint
store_image (const gchar *path)
{
  gchar *contents = NULL;
  gsize length = 0;
  gint id = 0;

  if (g_file_get_contents (path, &contents, &length, NULL))
    {
      /* purple_imgstore takes the data */
      id = purple_imgstore_add_with_id (contents, length, NULL);
    }
  remove_shared (path);
  return id > 0 ? (guint) id : 0;
}

static void
release_images (const guint *ids, guint count)
{
  for (guint i = 0; i < count; i++)
    {
      purple_imgstore_unref_by_id ((int) ids[i]);
    }
}

/* What the share is sent through: the account's IM conversation with the
 * peer, or its chat conversation for the room, with the Telepathy channel
 * that shows it. */
typedef struct {
  PurpleConnection *gc;
  PurpleConversation *conv;
  GObject *channel;
} ShareTarget;

static PurpleAccount *
find_account (const gchar *name)
{
  for (GList *l = purple_accounts_get_all (); l != NULL; l = l->next)
    {
      PurpleAccount *account = l->data;

      if (g_strcmp0 (purple_account_get_username (account), name) == 0
          && purple_account_is_connected (account)
          && ACCOUNT_GET_HAZE_CONNECTION (account) != NULL)
        {
          return account;
        }
    }
  return NULL;
}

static gboolean
find_target (const gchar *account_name, const gchar *chat, ShareTarget *target)
{
  PurpleAccount *account = find_account (account_name);
  HazeConnection *conn;

  if (account == NULL)
    return FALSE;
  conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  target->gc = purple_account_get_connection (account);
  /* The prpl lists its group chats in the buddy list, as rooms are joined */
  if (purple_blist_find_chat (account, chat) != NULL)
    {
      HazeMUChannel *room = haze_mu_channel_manager_ensure (conn->muc_manager, chat);

      target->channel = (GObject *) room;
      target->conv = room != NULL ? haze_mu_channel_get_conversation (room) : NULL;
    }
  else
    {
      HazeIMChannel *im = haze_im_channel_factory_ensure (conn->im_factory, chat);

      target->channel = (GObject *) im;
      target->conv = im != NULL ? haze_im_channel_get_conversation (im) : NULL;
    }
  return target->conv != NULL;
}

static void
send_markup (const ShareTarget *target, const gchar *markup)
{
  if (purple_conversation_get_type (target->conv) == PURPLE_CONV_TYPE_CHAT)
    purple_conv_chat_send (PURPLE_CONV_CHAT (target->conv), markup);
  else
    purple_conv_im_send (PURPLE_CONV_IM (target->conv), markup);
}

static void
send_document (const ShareTarget *target, const gchar *path)
{
  if (purple_conversation_get_type (target->conv) == PURPLE_CONV_TYPE_CHAT)
    serv_chat_send_file (target->gc, purple_conv_chat_get_id (PURPLE_CONV_CHAT (target->conv)), path);
  else
    serv_send_file (target->gc, purple_conversation_get_name (target->conv), path);
}

/* Tells the history of the share, as MessageSent does for a message sent
 * through the channel. */
static void
announce_sent (GObject *channel, const gchar *text, gint32 event_id)
{
  GPtrArray *parts = g_ptr_array_new_with_free_func ((GDestroyNotify) g_hash_table_unref);
  GHashTable *header = tp_asv_new (
      "message-type", G_TYPE_UINT, TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL,
      "message-sent", G_TYPE_INT64, (gint64) time (NULL),
      NULL);
  GHashTable *body = tp_asv_new (
      "content-type", G_TYPE_STRING, "text/plain",
      "content", G_TYPE_STRING, text,
      NULL);

  if (event_id >= 0)
    tp_asv_set_int32 (header, "x-commhistory-event-id", event_id);
  g_ptr_array_add (parts, header);
  g_ptr_array_add (parts, body);
  tp_svc_channel_interface_messages_emit_message_sent (channel, parts, 0, "");
  g_ptr_array_unref (parts);
}

static gboolean
share_files (const gchar *account_name, const gchar *chat, GVariant *configuration,
    const gchar *caption, gint32 event_id, GUnixFDList *fds)
{
  ShareTarget target = { NULL, NULL, NULL };
  GPtrArray *files = haze_share_files (configuration);
  GPtrArray *sent = g_ptr_array_new ();
  GPtrArray *documents = g_ptr_array_new_with_free_func (g_free);
  GArray *images = g_array_new (FALSE, FALSE, sizeof (guint));
  gchar *markup;
  gchar *text;
  gboolean shared = FALSE;

  if (fds == NULL || files->len == 0 || !find_target (account_name, chat, &target))
    goto out;

  for (guint i = 0; i < files->len; i++)
    {
      const HazeShareFile *file = g_ptr_array_index (files, i);
      gint fd = g_unix_fd_list_get (fds, file->handle, NULL);
      goffset size = 0;
      gchar *path;

      if (fd < 0)
        continue;
      path = copy_shared (fd, file->name, &size);
      close (fd);
      if (path == NULL)
        continue;
      if (haze_share_is_photo (file->type, (gsize) size))
        {
          guint id = store_image (path);

          g_free (path);
          if (id == 0)
            continue;
          g_array_append_val (images, id);
        }
      else
        {
          g_ptr_array_add (documents, path);
        }
      g_ptr_array_add (sent, (gpointer) file);
    }
  if (sent->len == 0)
    goto out;

  /* Photos carry the caption; with none, it goes ahead of the documents. */
  markup = haze_share_markup (caption, (const guint *) images->data, images->len);
  if (markup != NULL)
    send_markup (&target, markup);
  g_free (markup);
  release_images ((const guint *) images->data, images->len);
  for (guint i = 0; i < documents->len; i++)
    send_document (&target, g_ptr_array_index (documents, i));

  text = haze_share_text (caption, sent);
  announce_sent (target.channel, text, event_id);
  g_free (text);
  shared = TRUE;

out:
  g_array_unref (images);
  g_ptr_array_unref (documents);
  g_ptr_array_unref (sent);
  g_ptr_array_unref (files);
  return shared;
}

/* The account's group chats, which the prpl keeps in the buddy list: each
 * room as Haze and commhistory name it, and its title, sorted by title. */
static GVariant *
list_groups (const gchar *account_name)
{
  PurpleAccount *account = find_account (account_name);
  GPtrArray *groups = g_ptr_array_new_with_free_func (haze_group_free);
  GVariantBuilder builder;

  if (account != NULL)
    {
      PurplePlugin *prpl = purple_find_prpl (purple_account_get_protocol_id (account));
      PurplePluginProtocolInfo *info = prpl != NULL ? PURPLE_PLUGIN_PROTOCOL_INFO (prpl) : NULL;

      for (PurpleBlistNode *node = purple_blist_get_root (); node != NULL;
           node = purple_blist_node_next (node, FALSE))
        {
          PurpleChat *chat = (PurpleChat *) node;
          gchar *room;

          if (!PURPLE_BLIST_NODE_IS_CHAT (node) || purple_chat_get_account (chat) != account
              || info == NULL || info->get_chat_name == NULL)
            continue;
          room = info->get_chat_name (purple_chat_get_components (chat));
          if (room != NULL)
            g_ptr_array_add (groups, haze_group_new (room, purple_chat_get_name (chat)));
          g_free (room);
        }
    }
  haze_groups_sort (groups);

  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a(ss)"));
  for (guint i = 0; i < groups->len; i++)
    {
      const HazeGroup *group = groups->pdata[i];

      g_variant_builder_add (&builder, "(ss)", group->room, group->title);
    }
  g_ptr_array_unref (groups);
  return g_variant_new ("(a(ss))", &builder);
}

static void
method_call (GDBusConnection *connection, const gchar *sender, const gchar *path,
    const gchar *interface, const gchar *method, GVariant *parameters,
    GDBusMethodInvocation *invocation, gpointer data)
{
  const gchar *account;
  const gchar *chat;
  GVariant *configuration;
  const gchar *caption;
  gint32 event_id;
  gboolean sent;
  GUnixFDList *fds = g_dbus_message_get_unix_fd_list (
      g_dbus_method_invocation_get_message (invocation));

  (void) connection;
  (void) sender;
  (void) path;
  (void) interface;
  (void) data;
  if (g_strcmp0 (method, "ListGroups") == 0)
    {
      g_variant_get (parameters, "(&s)", &account);
      g_dbus_method_invocation_return_value (invocation, list_groups (account));
      return;
    }
  g_variant_get (parameters, "(&s&s@a{sv}&si)", &account, &chat, &configuration, &caption,
      &event_id);
  sent = share_files (account, chat, configuration, caption, event_id, fds);
  g_variant_unref (configuration);
  DEBUG ("share %s", sent ? "sent" : "refused");
  g_dbus_method_invocation_return_value (invocation, g_variant_new ("(b)", sent));
}

static const GDBusInterfaceVTable share_vtable = { method_call, NULL, NULL, { 0 } };

static void
bus_acquired (GDBusConnection *connection, const gchar *name, gpointer data)
{
  GDBusNodeInfo *info = g_dbus_node_info_new_for_xml (share_xml, NULL);

  (void) name;
  (void) data;
  g_dbus_connection_register_object (connection, SHARE_PATH, info->interfaces[0],
      &share_vtable, NULL, NULL, NULL);
  g_dbus_node_info_unref (info);
  haze_read_service_start (connection);
}

/* How long an uploaded document's copy stays: tdlib-purple ends the
 * transfer once uploaded, and only then sends the message, which tdlib
 * refuses without the file. */
#define KEEP_UPLOADED_SECONDS (60 * 60)

static gboolean
remove_later (gpointer data)
{
  remove_shared (data);
  return FALSE;
}

static gboolean
is_shared_upload (PurpleXfer *xfer)
{
  const gchar *path = purple_xfer_get_local_filename (xfer);

  return purple_xfer_get_type (xfer) == PURPLE_XFER_SEND && path != NULL && in_share_folder (path);
}

/* An uploaded document's copy goes after a while, a cancelled one at once;
 * any left at exit go at the next start. */
static void
transfer_complete (PurpleXfer *xfer, gpointer data)
{
  (void) data;
  if (is_shared_upload (xfer))
    g_timeout_add_seconds_full (G_PRIORITY_LOW, KEEP_UPLOADED_SECONDS, remove_later,
        g_strdup (purple_xfer_get_local_filename (xfer)), g_free);
}

static void
transfer_cancelled (PurpleXfer *xfer, gpointer data)
{
  (void) data;
  if (is_shared_upload (xfer))
    remove_shared (purple_xfer_get_local_filename (xfer));
}

void
haze_share_service_start (void)
{
  static int handle;
  gchar *folder = share_folder ();

  remove_tree (folder);
  g_free (folder);
  purple_signal_connect (purple_xfers_get_handle (), "file-send-complete", &handle,
      PURPLE_CALLBACK (transfer_complete), NULL);
  purple_signal_connect (purple_xfers_get_handle (), "file-send-cancel", &handle,
      PURPLE_CALLBACK (transfer_cancelled), NULL);
  g_bus_own_name (G_BUS_TYPE_SESSION, SHARE_NAME, G_BUS_NAME_OWNER_FLAGS_NONE,
      bus_acquired, NULL, NULL, NULL, NULL);
}
