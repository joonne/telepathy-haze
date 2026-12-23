/*
 * read-service.c — tell the protocol when the user read a conversation
 * Copyright © 2026 Jonne Pihlanen
 *
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#include "config.h"

#include "read-service.h"

#include <libpurple/account.h>
#include <libpurple/plugin.h>
#include <libpurple/prpl.h>
#include <libpurple/signals.h>

#include <telepathy-glib/telepathy-glib.h>

#include "connection.h"
#include "debug.h"
#include "im-channel.h"
#include "im-channel-factory.h"
#include "mu-channel.h"
#include "mu-channel-manager.h"

#define HISTORY_PATH "/io/github/sailfish_telepathy/History"
#define HISTORY_INTERFACE "io.github.sailfish_telepathy.History"
#define ACCOUNT_MANAGER "org.freedesktop.Telepathy.AccountManager"
#define ACCOUNT_INTERFACE "org.freedesktop.Telepathy.Account"

/* The account whose Haze connection has this object path. */
static PurpleAccount *
account_with_connection (const gchar *connection_path)
{
  for (GList *l = purple_accounts_get_all (); l != NULL; l = l->next)
    {
      PurpleAccount *account = l->data;
      HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);

      if (conn != NULL && purple_account_is_connected (account)
          && g_strcmp0 (tp_base_connection_get_object_path (
              TP_BASE_CONNECTION (conn)), connection_path) == 0)
        return account;
    }
  return NULL;
}

static void
connection_found (GObject *source, GAsyncResult *result, gpointer data)
{
  gchar *token = data;
  GVariant *reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source),
      result, NULL);

  if (reply != NULL)
    {
      GVariant *value = NULL;
      PurpleAccount *account;

      g_variant_get (reply, "(v)", &value);
      account = g_variant_is_of_type (value, G_VARIANT_TYPE_OBJECT_PATH)
          ? account_with_connection (g_variant_get_string (value, NULL))
          : NULL;
      if (account != NULL)
        {
          PurplePlugin *prpl = purple_find_prpl (
              purple_account_get_protocol_id (account));

          DEBUG ("conversation read on %s", purple_account_get_protocol_id (account));
          if (prpl != NULL)
            purple_signal_emit (prpl, "mark-read", account, token);
        }
      g_variant_unref (value);
      g_variant_unref (reply);
    }
  g_free (token);
}

/* The announcement names the account by its Mission Control path; Mission
 * Control knows which connection that account has. */
static void
conversation_read (GDBusConnection *connection, const gchar *sender,
    const gchar *path, const gchar *interface, const gchar *signal,
    GVariant *parameters, gpointer data)
{
  const gchar *account_path = NULL;
  const gchar *remote_uid = NULL;
  const gchar *token = NULL;

  (void) sender;
  (void) path;
  (void) interface;
  (void) signal;
  (void) data;
  if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(sss)")))
    return;
  g_variant_get (parameters, "(&s&s&s)", &account_path, &remote_uid, &token);
  (void) remote_uid;
  if (!g_str_has_prefix (account_path, TP_ACCOUNT_OBJECT_PATH_BASE "haze/")
      || !g_variant_is_object_path (account_path))
    return;

  g_dbus_connection_call (connection, ACCOUNT_MANAGER, account_path,
      "org.freedesktop.DBus.Properties", "Get",
      g_variant_new ("(ss)", ACCOUNT_INTERFACE, "Connection"),
      G_VARIANT_TYPE ("(v)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
      connection_found, g_strdup (token));
}

/* tdlib-purple: the peer read the message we sent with this token. */
static void
message_read (PurpleAccount *account, const char *who, const char *token,
    gpointer data)
{
  HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  HazeIMChannel *channel;

  (void) data;
  if (conn == NULL || who == NULL || token == NULL)
    return;
  channel = haze_im_channel_factory_ensure (conn->im_factory, who);
  if (channel != NULL)
    haze_im_channel_report_read (channel, token);
}

/* tdlib-purple: a message was edited; replace the one shown with this token. */
static void
im_message_edited (PurpleAccount *account, const char *who, const char *sender,
    const char *token, const char *text, gpointer data)
{
  HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  HazeIMChannel *channel;

  (void) data;
  if (conn == NULL || who == NULL || token == NULL || text == NULL)
    return;
  channel = haze_im_channel_factory_ensure (conn->im_factory, who);
  if (channel != NULL)
    haze_im_channel_receive_edit (channel, sender == NULL || sender[0] == '\0',
        token, text);
}

static void
chat_message_edited (PurpleAccount *account, const char *room,
    const char *sender, const char *token, const char *text, gpointer data)
{
  HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  HazeMUChannel *channel;

  (void) data;
  if (conn == NULL || room == NULL || token == NULL || text == NULL)
    return;
  channel = haze_mu_channel_manager_ensure (conn->muc_manager, room);
  if (channel != NULL)
    haze_mu_channel_receive_edit (channel, sender, token, text);
}

/* tdlib-purple: a reaction to the message with this token, by the reactor
 * named (none for ours, made on any device), or its removal (no emoji).
 * Shown here, kept on that message by commhistoryd, which tells of it in its
 * own words: the protocol's text for it is not used, and the protocol writes
 * no line of its own. The line's token came just before. */
static gboolean
im_message_reacted (PurpleAccount *account, const char *who,
    const char *reactor, const char *token, const char *emoji,
    const char *text, gpointer data)
{
  HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  HazeIMChannel *channel;

  (void) data;
  (void) text;
  if (conn == NULL || who == NULL || token == NULL || emoji == NULL)
    return FALSE;
  channel = haze_im_channel_factory_ensure (conn->im_factory, who);
  if (channel == NULL)
    return FALSE;
  haze_im_channel_receive_reaction (channel,
      reactor == NULL || reactor[0] == '\0', conn->message_token, token,
      emoji);
  return TRUE;
}

static gboolean
chat_message_reacted (PurpleAccount *account, const char *room,
    const char *reactor, const char *token, const char *emoji,
    const char *text, gpointer data)
{
  HazeConnection *conn = ACCOUNT_GET_HAZE_CONNECTION (account);
  HazeMUChannel *channel;

  (void) data;
  (void) text;
  if (conn == NULL || room == NULL || token == NULL || emoji == NULL)
    return FALSE;
  channel = haze_mu_channel_manager_ensure (conn->muc_manager, room);
  if (channel == NULL)
    return FALSE;
  haze_mu_channel_receive_reaction (channel, reactor, conn->message_token,
      token, emoji);
  return TRUE;
}

static GDBusConnection *bus = NULL;

/* tdlib-purple: the chat was read up to the message with this token, here or
 * on another device. commhistoryd marks it read in the history. */
static void
chat_read (PurpleAccount *account, const char *token, gpointer data)
{
  (void) account;
  (void) data;
  if (bus == NULL || token == NULL)
    return;
  g_dbus_connection_emit_signal (bus, NULL, "/io/github/sailfish_telepathy/Haze",
      "io.github.sailfish_telepathy.Haze.Read", "ReadElsewhere",
      g_variant_new ("(s)", token), NULL);
}

/* tdlib-purple: a message was deleted for everyone. commhistoryd removes it
 * from the history. */
static void
message_deleted (PurpleAccount *account, const char *token, gpointer data)
{
  (void) account;
  (void) data;
  if (bus == NULL || token == NULL)
    return;
  g_dbus_connection_emit_signal (bus, NULL, "/io/github/sailfish_telepathy/Haze",
      "io.github.sailfish_telepathy.Haze.History", "MessageDeleted",
      g_variant_new ("(s)", token), NULL);
}

/* tdlib-purple: our message sent with this token is known by its network's
 * token now. commhistoryd renames it, so that it is found by the network's
 * token in later sessions too; telling it is renaming. */
static gboolean
outgoing_message_sent (PurpleAccount *account, const char *token,
    const char *network_token, gpointer data)
{
  (void) account;
  (void) data;
  if (bus == NULL || token == NULL || network_token == NULL)
    return FALSE;
  return g_dbus_connection_emit_signal (bus, NULL, "/io/github/sailfish_telepathy/Haze",
      "io.github.sailfish_telepathy.History", "MessageRenamed",
      g_variant_new ("(ss)", token, network_token), NULL);
}

void
haze_read_service_start (GDBusConnection *connection)
{
  static int handle;

  bus = g_object_ref (connection);

  /* Protocols without the signal ignore the connection. */
  for (GList *l = purple_plugins_get_protocols (); l != NULL; l = l->next)
    {
      purple_signal_connect (l->data, "message-read", &handle,
          PURPLE_CALLBACK (message_read), NULL);
      purple_signal_connect (l->data, "chat-read", &handle,
          PURPLE_CALLBACK (chat_read), NULL);
      purple_signal_connect (l->data, "im-message-edited", &handle,
          PURPLE_CALLBACK (im_message_edited), NULL);
      purple_signal_connect (l->data, "chat-message-edited", &handle,
          PURPLE_CALLBACK (chat_message_edited), NULL);
      purple_signal_connect (l->data, "message-deleted", &handle,
          PURPLE_CALLBACK (message_deleted), NULL);
      purple_signal_connect (l->data, "outgoing-message-sent", &handle,
          PURPLE_CALLBACK (outgoing_message_sent), NULL);
      purple_signal_connect (l->data, "im-message-reacted", &handle,
          PURPLE_CALLBACK (im_message_reacted), NULL);
      purple_signal_connect (l->data, "chat-message-reacted", &handle,
          PURPLE_CALLBACK (chat_message_reacted), NULL);
    }

  g_dbus_connection_signal_subscribe (connection, NULL, HISTORY_INTERFACE,
      "ConversationRead", HISTORY_PATH, NULL, G_DBUS_SIGNAL_FLAGS_NONE,
      conversation_read, NULL, NULL);
}
