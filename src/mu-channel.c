/*
 * mu-channel.c - HazeMuChannel source
 *
 * Copyright (C) 2023 Ivaylo Dimitrov <ivo.g.dimitrov.75@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

#include <telepathy-glib/channel-iface.h>
#include <telepathy-glib/dbus.h>
#include <telepathy-glib/exportable-channel.h>
#include <telepathy-glib/interfaces.h>
#include <telepathy-glib/svc-generic.h>

#include <libpurple/buddyicon.h>
#include <libpurple/imgstore.h>
#include <libpurple/prpl.h>
#include <libpurple/server.h>
#include <libpurple/signals.h>

#include "mu-channel.h"
#include "connection.h"
#include "debug.h"
#include "conversation-ui.h"
#include "message-reaction.h"
#include "message-route.h"
#include "received-media.h"
#include "privacy.h"
#include "protocol-actions.h"
#include "room-join.h"
#include "room-description.h"
#include "room-picture.h"
#include "member-role.h"
#include "extensions/extensions.h"
#include "room-title.h"
#include "room-member.h"
#include "connection-aliasing.h"


/* properties */
enum
{
  PROP_CONNECTION = 1,
  PROP_OBJECT_PATH,
  PROP_CHANNEL_TYPE,
  PROP_HANDLE_TYPE,
  PROP_HANDLE,
  PROP_TARGET_ID,
  PROP_INTERFACES,
  PROP_INITIATOR_HANDLE,
  PROP_INITIATOR_ID,
  PROP_REQUESTED,
  PROP_CHANNEL_PROPERTIES,
  PROP_CHANNEL_DESTROYED,

  LAST_PROPERTY
};

struct _HazeMUChannelPrivate
{
    HazeConnection *conn;
    char *object_path;
    TpHandle handle;
    TpHandle initiator;

    PurpleConversation *conv;

    gboolean closed;
    gboolean dispose_has_run;
};

static void channel_iface_init (gpointer, gpointer);
static void destroyable_iface_init (gpointer g_iface, gpointer iface_data);
static void chat_state_iface_init (gpointer g_iface, gpointer iface_data);
static void picture_iface_init (gpointer g_iface, gpointer iface_data);
static TpHandle _member_handle (HazeMUChannel *self, const char *who);

G_DEFINE_TYPE_WITH_CODE(HazeMUChannel, haze_mu_channel, G_TYPE_OBJECT,
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL, channel_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_TYPE_TEXT,
        tp_message_mixin_text_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_GROUP,
        tp_group_mixin_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_ROOM, NULL);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_ROOM_CONFIG, NULL);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_MESSAGES,
        tp_message_mixin_messages_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_CHANNEL_IFACE, NULL);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_DESTROYABLE,
        destroyable_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_CHANNEL_INTERFACE_CHAT_STATE,
        chat_state_iface_init);
    G_IMPLEMENT_INTERFACE (HAZE_TYPE_SVC_CHANNEL_INTERFACE_PICTURE,
        picture_iface_init);
    G_IMPLEMENT_INTERFACE (HAZE_TYPE_SVC_CHANNEL_INTERFACE_MEMBER_ROLES, NULL);
    G_IMPLEMENT_INTERFACE (TP_TYPE_SVC_DBUS_PROPERTIES,
        tp_dbus_properties_mixin_iface_init);
    G_IMPLEMENT_INTERFACE (TP_TYPE_EXPORTABLE_CHANNEL, NULL))

static void
haze_mu_channel_close (TpSvcChannel *iface,
                       DBusGMethodInvocation *context)
{
    HazeMUChannel *self = HAZE_MU_CHANNEL (iface);
    HazeMUChannelPrivate *priv = self->priv;

    if (priv->closed)
    {
        DEBUG ("Already closed");
        goto out;
    }

    /* requires support from TpChannelManager */
    if (tp_message_mixin_has_pending_messages ((GObject *) self, NULL))
    {
        if (priv->initiator != priv->handle)
        {
            g_assert (priv->initiator != 0);
            g_assert (priv->handle != 0);

            priv->initiator = priv->handle;
        }

        tp_message_mixin_set_rescued ((GObject *) self);
    }
    else
    {
        purple_conversation_destroy (priv->conv);
        priv->conv = NULL;
        priv->closed = TRUE;
    }

    tp_svc_channel_emit_closed (iface);

out:
    tp_svc_channel_return_from_close(context);
}

static void
haze_mu_channel_get_channel_type (TpSvcChannel *iface,
                                  DBusGMethodInvocation *context)
{
    tp_svc_channel_return_from_get_channel_type (context,
        TP_IFACE_CHANNEL_TYPE_TEXT);
}

static void
haze_mu_channel_get_handle (TpSvcChannel *iface,
                            DBusGMethodInvocation *context)
{
    HazeMUChannel *self = HAZE_MU_CHANNEL (iface);

    tp_svc_channel_return_from_get_handle (context, TP_HANDLE_TYPE_ROOM,
        self->priv->handle);
}

static gboolean
_chat_state_available (HazeMUChannel *chan)
{
    PurplePluginProtocolInfo *prpl_info =
        PURPLE_PLUGIN_PROTOCOL_INFO (chan->priv->conn->account->gc->prpl);

    return (prpl_info->send_typing != NULL);
}

static const char * const*
_haze_mu_channel_interfaces (HazeMUChannel *chan)
{
  static const char * const interfaces[] = {
      TP_IFACE_CHANNEL_INTERFACE_CHAT_STATE,
      TP_IFACE_CHANNEL_INTERFACE_GROUP,
      TP_IFACE_CHANNEL_INTERFACE_MESSAGES,
      TP_IFACE_CHANNEL_INTERFACE_DESTROYABLE,
      TP_IFACE_CHANNEL_INTERFACE_ROOM,
      TP_IFACE_CHANNEL_INTERFACE_ROOM_CONFIG,
      HAZE_IFACE_CHANNEL_INTERFACE_PICTURE,
      HAZE_IFACE_CHANNEL_INTERFACE_MEMBER_ROLES,
      NULL
  };

  return interfaces;
}

static void
haze_mu_channel_get_interfaces (TpSvcChannel *iface,
                                DBusGMethodInvocation *context)
{
    tp_svc_channel_return_from_get_interfaces (context,
        (const char **)_haze_mu_channel_interfaces (HAZE_MU_CHANNEL (iface)));
}

static void
channel_iface_init (gpointer g_iface, gpointer iface_data)
{
    TpSvcChannelClass *klass = (TpSvcChannelClass *)g_iface;

#define IMPLEMENT(x) tp_svc_channel_implement_##x (\
    klass, haze_mu_channel_##x)
    IMPLEMENT(close);
    IMPLEMENT(get_channel_type);
    IMPLEMENT(get_handle);
    IMPLEMENT(get_interfaces);
#undef IMPLEMENT
}

/**
 * haze_mu_channel_destroy
 *
 * Implements D-Bus method Destroy
 * on interface org.freedesktop.Telepathy.Channel.Interface.Destroyable
 */
static void
haze_mu_channel_destroy (TpSvcChannelInterfaceDestroyable *iface,
                         DBusGMethodInvocation *context)
{
    HazeMUChannel *self = HAZE_MU_CHANNEL (iface);

    g_assert (HAZE_IS_MU_CHANNEL (self));

    DEBUG ("called on %p", self);

    /* Clear out any pending messages */
    tp_message_mixin_clear ((GObject *) self);

    /* Close() and Destroy() have the same signature, so we can safely
     * chain to the other function now */
    haze_mu_channel_close ((TpSvcChannel *) self, context);
}

static void
destroyable_iface_init (gpointer g_iface,
                        gpointer iface_data)
{
    TpSvcChannelInterfaceDestroyableClass *klass = g_iface;

#define IMPLEMENT(x) tp_svc_channel_interface_destroyable_implement_##x (\
    klass, haze_mu_channel_##x)
    IMPLEMENT(destroy);
#undef IMPLEMENT
}

static const gchar *typing_state_names[] = {
    "not typing",
    "typing",
    "typed"
};

static gboolean
resend_typing_cb (gpointer data)
{
    PurpleConversation *conv = (PurpleConversation *)data;
    HazeConversationUiData *ui_data = PURPLE_CONV_GET_HAZE_UI_DATA (conv);
    PurpleConnection *gc = purple_conversation_get_gc (conv);
    const gchar *who = purple_conversation_get_name (conv);
    PurpleTypingState typing = ui_data->active_state;

    DEBUG ("resending '%s' to %s", typing_state_names[typing], who);
    if (serv_send_typing (gc, who, typing))
    {
        return TRUE; /* Let's keep doing this thang. */
    }
    else
    {
        DEBUG ("clearing resend_typing_cb timeout");
        ui_data->resend_typing_timeout_id = 0;
        return FALSE;
    }
}

static gboolean
_set_chat_state(PurpleConversation *conv,
                guint state,
                DBusGMethodInvocation *context)
{
    HazeConversationUiData *ui_data = PURPLE_CONV_GET_HAZE_UI_DATA (conv);
    PurpleConnection *gc = purple_conversation_get_gc (conv);
    const gchar *who = purple_conversation_get_name (conv);
    GError *error = NULL;
    PurpleTypingState typing = PURPLE_NOT_TYPING;
    guint timeout;

    if (ui_data->resend_typing_timeout_id)
    {
        DEBUG ("clearing existing resend_typing_cb timeout");
        g_source_remove (ui_data->resend_typing_timeout_id);
        ui_data->resend_typing_timeout_id = 0;
    }

    switch (state)
    {
        case TP_CHANNEL_CHAT_STATE_GONE:
            DEBUG ("The Gone state may not be explicitly set");
            g_set_error (&error, TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
                "The Gone state may not be explicitly set");
            break;
        case TP_CHANNEL_CHAT_STATE_INACTIVE:
        case TP_CHANNEL_CHAT_STATE_ACTIVE:
            typing = PURPLE_NOT_TYPING;
            break;
        case TP_CHANNEL_CHAT_STATE_PAUSED:
            typing = PURPLE_TYPED;
            break;
        case TP_CHANNEL_CHAT_STATE_COMPOSING:
            typing = PURPLE_TYPING;
            break;
        default:
            DEBUG ("Invalid chat state: %u", state);
            g_set_error (&error, TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
                "Invalid chat state: %u", state);
    }

    if (error)
    {
          dbus_g_method_return_error (context, error);
          g_error_free (error);
          return FALSE;
    }

    DEBUG ("sending '%s' to %s", typing_state_names[typing], who);

    ui_data->active_state = typing;
    timeout = serv_send_typing (gc, who, typing);
    /* Apparently some protocols need you to repeatedly set the typing state,
     * so let's rig up a callback to do that.  serv_send_typing returns the
     * number of seconds till the state times out, or 0 if states don't time
     * out.
     *
     * That said, it would be stupid to repeatedly send not typing, so let's
     * not do that.
     */
    if (timeout && typing != PURPLE_NOT_TYPING)
    {
        ui_data->resend_typing_timeout_id = g_timeout_add (timeout * 1000,
            resend_typing_cb, conv);
    }

    return TRUE;
}

static void
haze_mu_channel_set_chat_state (TpSvcChannelInterfaceChatState *self,
                                guint state,
                                DBusGMethodInvocation *context)
{
    HazeMUChannel *chan = HAZE_MU_CHANNEL (self);
    PurpleConversation *conv = chan->priv->conv;
    HazeConversationUiData *ui_data = PURPLE_CONV_GET_HAZE_UI_DATA (conv);
    gboolean chat_active = state != TP_CHANNEL_CHAT_STATE_INACTIVE;

    if (chat_active && ui_data->chat_active != chat_active)
        purple_conversation_update(conv, PURPLE_CONV_UPDATE_UNSEEN);

    ui_data->chat_active = chat_active;

    if (_chat_state_available (chan) && !_set_chat_state (conv, state, context))
        return;

    tp_svc_channel_interface_chat_state_return_from_set_chat_state (context);
}

static void
chat_state_iface_init (gpointer g_iface, gpointer iface_data)
{
    TpSvcChannelInterfaceChatStateClass *klass =
        (TpSvcChannelInterfaceChatStateClass *)g_iface;
#define IMPLEMENT(x) tp_svc_channel_interface_chat_state_implement_##x (\
    klass, haze_mu_channel_##x)
    IMPLEMENT(set_chat_state);
#undef IMPLEMENT
}

static void
haze_mu_channel_send (GObject *obj,
                      TpMessage *message,
                      TpMessageSendingFlags send_flags)
{
  HazeMUChannel *self = HAZE_MU_CHANNEL (obj);
  const GHashTable *header, *body;
  const gchar *content_type, *text;
  guint type = 0;
  PurpleMessageFlags flags = 0;
  gchar *escaped, *line_broken, *reapostrophised;
  GError *error = NULL;
  const HazeOutgoingAction action = haze_outgoing_action (message);

  /* As in private chats: a reaction or an edit is the protocol's to do */
  if (haze_protocol_acts_on (&action))
    {
      gchar *token = NULL;
      const gchar *new_text = tp_message_count_parts (message) == 2
          ? tp_asv_get_string (tp_message_peek (message, 1), "content") : NULL;

      if (!haze_protocol_act (purple_conversation_get_account (self->priv->conv),
              &action, new_text, &token, &error))
        goto err;
      tp_message_mixin_sent (obj, message, 0, token, NULL);
      g_free (token);
      return;
    }

  if (tp_message_count_parts (message) != 2)
    {
      error = g_error_new (TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
          "messages must have a single plain-text part");
      goto err;
    }

  header = tp_message_peek (message, 0);
  body = tp_message_peek (message, 1);

  type = tp_asv_get_uint32 (header, "message-type", NULL);
  content_type = tp_asv_get_string (body, "content-type");
  text = tp_asv_get_string (body, "content");

  if (tp_strdiff (content_type, "text/plain"))
    {
      error = g_error_new (TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
          "messages must have a single plain-text part");
      goto err;
    }

  if (text == NULL)
    {
      error = g_error_new (TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
          "message body must be a UTF-8 string");
      goto err;
    }

  switch (type)
    {
    case TP_CHANNEL_TEXT_MESSAGE_TYPE_ACTION:
      /* XXX this is not good enough for prpl-irc, which has a slash-command
       *     for actions and doesn't do special stuff to messages which happen
       *     to start with "/me ".
       */
      text = g_strconcat ("/me ", text, NULL);
      break;
    case TP_CHANNEL_TEXT_MESSAGE_TYPE_AUTO_REPLY:
      flags |= PURPLE_MESSAGE_AUTO_RESP;
      /* fall-through */
    case TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL:
      text = g_strdup (text);
      break;
    /* TODO: libpurple should probably have a NOTICE flag, and then we could
     * support TP_CHANNEL_TEXT_MESSAGE_TYPE_NOTICE.
     */
    default:
      error = g_error_new (TP_ERROR, TP_ERROR_NOT_IMPLEMENTED,
          "unsupported message type: %u", type);
      goto err;
    }

  escaped = g_markup_escape_text (text, -1);
  /* avoid line breaks being swallowed! */
  line_broken = purple_strreplace (escaped, "\n", "<br>");
  /* This is a workaround for prpl-yahoo, which in libpurple <= 2.3.1 could
   * not deal with &apos; and would send it literally.
   * TODO: When we depend on new enough libpurple, remove this workaround.
   */
  reapostrophised = purple_strreplace (line_broken, "&apos;", "'");

  /* As in private chats: the protocol learns the message's token right
   * before sending it, and what it replies to */
  {
    PurpleAccount *account = purple_conversation_get_account (self->priv->conv);
    PurplePlugin *prpl = purple_find_prpl (purple_account_get_protocol_id (account));
    gchar *token = haze_protocol_new_token ();

    if (prpl != NULL)
      purple_signal_emit (prpl, "outgoing-token", account, token);
    if (action.kind == HAZE_OUTGOING_REPLY)
      haze_protocol_reply_to (account, action.target);
    purple_conv_chat_send_with_flags (PURPLE_CONV_CHAT (self->priv->conv),
        reapostrophised, flags);

    g_free (reapostrophised);
    g_free (line_broken);
    g_free (escaped);

    tp_message_mixin_sent (obj, message, 0, token, NULL);
    g_free (token);
  }
  return;

err:
  g_assert (error != NULL);
  tp_message_mixin_sent (obj, message, 0, NULL, error);
  g_error_free (error);
}

static void
haze_mu_channel_get_property (GObject    *object,
                              guint       property_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
    HazeMUChannel *chan = HAZE_MU_CHANNEL (object);
    HazeMUChannelPrivate *priv = chan->priv;
    TpBaseConnection *base_conn = (TpBaseConnection *) priv->conn;

    switch (property_id) {
        case PROP_OBJECT_PATH:
            g_value_set_string (value, priv->object_path);
            break;
        case PROP_CHANNEL_TYPE:
            g_value_set_static_string (value, TP_IFACE_CHANNEL_TYPE_TEXT);
            break;
        case PROP_HANDLE_TYPE:
            g_value_set_uint (value, TP_HANDLE_TYPE_ROOM);
            break;
        case PROP_HANDLE:
            g_value_set_uint (value, priv->handle);
            break;
        case PROP_TARGET_ID:
        {
            TpHandleRepoIface *repo = tp_base_connection_get_handles (base_conn,
                TP_HANDLE_TYPE_CONTACT);

            g_value_set_string (value, tp_handle_inspect (repo, priv->handle));
            break;
        }
        case PROP_INITIATOR_HANDLE:
            g_value_set_uint (value, priv->initiator);
            break;
        case PROP_INITIATOR_ID:
        {
            TpHandleRepoIface *repo = tp_base_connection_get_handles (base_conn,
                TP_HANDLE_TYPE_CONTACT);

            g_value_set_string (value, tp_handle_inspect (repo, priv->initiator));
            break;
        }
        case PROP_REQUESTED:
            g_value_set_boolean (value,
                (priv->initiator == base_conn->self_handle));
            break;
        case PROP_CONNECTION:
            g_value_set_object (value, priv->conn);
            break;
        case PROP_INTERFACES:
            g_value_set_boxed (value, _haze_mu_channel_interfaces (chan));
            break;
        case PROP_CHANNEL_DESTROYED:
            g_value_set_boolean (value, priv->closed);
            break;
        case PROP_CHANNEL_PROPERTIES:
            g_value_take_boxed (value,
                tp_dbus_properties_mixin_make_properties_hash (object,
                    TP_IFACE_CHANNEL, "TargetHandle",
                    TP_IFACE_CHANNEL, "TargetHandleType",
                    TP_IFACE_CHANNEL, "ChannelType",
                    TP_IFACE_CHANNEL, "TargetID",
                    TP_IFACE_CHANNEL, "InitiatorHandle",
                    TP_IFACE_CHANNEL, "InitiatorID",
                    TP_IFACE_CHANNEL, "Requested",
                    TP_IFACE_CHANNEL, "Interfaces",
                    TP_IFACE_CHANNEL_INTERFACE_MESSAGES,
                        "MessagePartSupportFlags",
                    TP_IFACE_CHANNEL_INTERFACE_MESSAGES,
                        "DeliveryReportingSupport",
                    TP_IFACE_CHANNEL_INTERFACE_MESSAGES,
                        "SupportedContentTypes",
                    TP_IFACE_CHANNEL_INTERFACE_MESSAGES, "MessageTypes",
                    NULL));
            break;
        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
            break;
    }
}

static void
haze_mu_channel_set_property (GObject     *object,
                              guint        property_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
    HazeMUChannel *chan = HAZE_MU_CHANNEL (object);
    HazeMUChannelPrivate *priv = chan->priv;

    switch (property_id) {
        case PROP_OBJECT_PATH:
            g_free (priv->object_path);
            priv->object_path = g_value_dup_string (value);
            break;
        case PROP_HANDLE:
            /* we don't ref it here because we don't have access to the
             * contact repo yet - instead we ref it in the constructor.
             */
            priv->handle = g_value_get_uint (value);
            break;
        case PROP_INITIATOR_HANDLE:
            /* similarly we can't ref this yet */
            priv->initiator = g_value_get_uint (value);
            break;
        case PROP_CHANNEL_TYPE:
        case PROP_HANDLE_TYPE:
            /* this property is writable in the interface, but not actually
             * meaningfully changable on this channel, so we do nothing.
             */
            break;
        case PROP_CONNECTION:
            priv->conn = g_value_get_object (value);
            break;
        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
            break;
    }
}

static const TpChannelTextMessageType supported_message_types[] = {
    TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL,
    TP_CHANNEL_TEXT_MESSAGE_TYPE_ACTION,
    TP_CHANNEL_TEXT_MESSAGE_TYPE_AUTO_REPLY,
};

static const gchar * const supported_content_types[] = {
    "text/plain",
    NULL
};

static void
haze_mu_channel_constructed (GObject *obj)
{
    HazeMUChannel *chan = HAZE_MU_CHANNEL (obj);
    HazeMUChannelPrivate *priv = chan->priv;
    TpBaseConnection *conn = (TpBaseConnection *) (priv->conn);
    TpHandleRepoIface *contact_handles =
        tp_base_connection_get_handles(conn, TP_HANDLE_TYPE_CONTACT);
    TpHandle self_handle = tp_base_connection_get_self_handle (conn);
    TpDBusDaemon *bus;

    G_OBJECT_CLASS (haze_mu_channel_parent_class)->constructed (obj);

    g_assert (priv->initiator != 0);

    tp_group_mixin_init(obj, G_STRUCT_OFFSET(HazeMUChannel, group),
        contact_handles, self_handle);
    tp_group_mixin_change_flags(obj, TP_CHANNEL_GROUP_FLAG_PROPERTIES, 0);

    tp_message_mixin_init (obj, G_STRUCT_OFFSET (HazeMUChannel, messages),
        conn);
    tp_message_mixin_implement_sending (obj, haze_mu_channel_send,
        G_N_ELEMENTS (supported_message_types), supported_message_types, 0,
        TP_DELIVERY_REPORTING_SUPPORT_FLAG_RECEIVE_SUCCESSES |
        TP_DELIVERY_REPORTING_SUPPORT_FLAG_RECEIVE_FAILURES,
        supported_content_types);

    bus = tp_base_connection_get_dbus_daemon (conn);
    tp_dbus_daemon_register_object (bus, priv->object_path, obj);

    priv->closed = FALSE;
    priv->dispose_has_run = FALSE;
}

static void
haze_mu_channel_dispose (GObject *obj)
{
    HazeMUChannel *chan = HAZE_MU_CHANNEL (obj);
    HazeMUChannelPrivate *priv = chan->priv;

    if (priv->dispose_has_run)
        return;

    priv->dispose_has_run = TRUE;

    if (!priv->closed)
    {
        purple_conversation_destroy (priv->conv);
        priv->conv = NULL;
        tp_svc_channel_emit_closed (obj);
        priv->closed = TRUE;
    }

    g_free (priv->object_path);
    tp_message_mixin_finalize (obj);
    tp_group_mixin_finalize(obj);

    G_OBJECT_CLASS (haze_mu_channel_parent_class)->dispose (obj);
}

static gboolean
haze_mu_channel_add_member(GObject *gobj, TpHandle handle, const gchar *message,
    GError **error)
{
    DEBUG("");
    return TRUE;
}

static gboolean
haze_mu_channel_remove_member(GObject *gobj, TpHandle handle,
const gchar *message, GError **error)
{
    DEBUG("");
    return TRUE;
}

/* Room2 and RoomConfig1 are read-only: a prpl chat only has a name, a title,
 * which clients such as commhistoryd show as the conversation name, and a
 * topic, given as the room's description. */
/* The room's picture: the prpl's custom icon for its buddy list chat. */
static GValueArray *
_room_picture (HazeMUChannel *self)
{
    HazeMUChannelPrivate *priv = self->priv;
    PurpleChat *chat = priv->conv == NULL ? NULL : purple_blist_find_chat (
        priv->conn->account, purple_conversation_get_name (priv->conv));
    PurpleStoredImage *image = chat == NULL ? NULL
        : purple_buddy_icons_node_find_custom_icon ((PurpleBlistNode *) chat);
    const gchar *type = image == NULL ? ""
        : haze_room_picture_type (purple_imgstore_get_extension (image));
    GArray *bytes = g_array_new (FALSE, FALSE, sizeof (guchar));
    GValueArray *picture;

    if (*type != '\0')
        g_array_append_vals (bytes, purple_imgstore_get_data (image),
            purple_imgstore_get_size (image));
    picture = tp_value_array_build (2,
        DBUS_TYPE_G_UCHAR_ARRAY, bytes,
        G_TYPE_STRING, type,
        G_TYPE_INVALID);

    g_array_unref (bytes);
    if (image != NULL)
        purple_imgstore_unref (image);
    return picture;
}

/* MemberRoles1: the roles the chat buddies' flags give them, and the titles
 * prpls give them as their "title" attribute. */
static void
member_roles_props_getter (GObject *object,
                           GQuark iface,
                           GQuark name,
                           GValue *value,
                           gpointer getter_data)
{
    HazeMUChannel *self = HAZE_MU_CHANNEL (object);
    gboolean roles = !tp_strdiff (g_quark_to_string (name), "Roles");
    GHashTable *map = roles
        ? g_hash_table_new (NULL, NULL)
        : g_hash_table_new_full (NULL, NULL, NULL, g_free);
    GList *users = self->priv->conv == NULL ? NULL
        : purple_conv_chat_get_users (PURPLE_CONV_CHAT (self->priv->conv));

    for (; users != NULL; users = users->next)
    {
        PurpleConvChatBuddy *buddy = users->data;
        TpHandle handle = _member_handle (self, buddy->name);
        guint role = haze_member_role (buddy->flags);
        const gchar *title = purple_conv_chat_cb_get_attribute (buddy,
            "title");

        if (handle == 0)
            continue;
        if (roles && role != 0)
            g_hash_table_insert (map, GUINT_TO_POINTER (handle),
                GUINT_TO_POINTER (role));
        else if (!roles && !tp_str_empty (title))
            g_hash_table_insert (map, GUINT_TO_POINTER (handle),
                g_strdup (title));
    }

    g_value_take_boxed (value, map);
}

/* Picture1 is read-only: who changed a chat's picture, and when, is the
 * prpl's to know, and setting one is the protocol's. */
static void
picture_props_getter (GObject *object,
                      GQuark iface,
                      GQuark name,
                      GValue *value,
                      gpointer getter_data)
{
    const gchar *prop = g_quark_to_string (name);

    if (!tp_strdiff (prop, "Picture"))
        g_value_take_boxed (value, _room_picture (HAZE_MU_CHANNEL (object)));
    else if (!tp_strdiff (prop, "Actor"))
        g_value_set_string (value, "");
    else if (!tp_strdiff (prop, "ActorHandle"))
        g_value_set_uint (value, 0);
    else if (!tp_strdiff (prop, "Timestamp"))
        g_value_set_int64 (value, G_MAXINT64);
    else if (!tp_strdiff (prop, "CanSet"))
        g_value_set_boolean (value, FALSE);
    else if (!tp_strdiff (prop, "SupportedMIMETypes"))
        g_value_take_boxed (value, g_new0 (gchar *, 1));
    else
        g_value_set_uint (value, 0);
}

static void
haze_mu_channel_set_picture (HazeSvcChannelInterfacePicture *iface,
                             const GArray *picture,
                             const gchar *mime_type,
                             DBusGMethodInvocation *context)
{
    GError error = { TP_ERROR, TP_ERROR_NOT_IMPLEMENTED,
        "A chat's picture is set on its network" };

    dbus_g_method_return_error (context, &error);
}

static void
picture_iface_init (gpointer g_iface, gpointer iface_data)
{
    HazeSvcChannelInterfacePictureClass *klass = g_iface;

    haze_svc_channel_interface_picture_implement_set_picture (klass,
        haze_mu_channel_set_picture);
}

static void
room_props_getter (GObject *object,
                   GQuark iface,
                   GQuark name,
                   GValue *value,
                   gpointer getter_data)
{
    HazeMUChannelPrivate *priv = HAZE_MU_CHANNEL (object)->priv;
    const gchar *prop = g_quark_to_string (name);
    gchar *room_name = NULL;

    g_object_get (object, "target-id", &room_name, NULL);

    if (!tp_strdiff (prop, "RoomName"))
    {
        g_value_set_string (value, room_name);
    }
    else if (!tp_strdiff (prop, "Server"))
    {
        /* D-Bus strings cannot be NULL */
        g_value_set_static_string (value, "");
    }
    else if (!tp_strdiff (prop, "Title"))
    {
        const gchar *title = priv->conv != NULL ?
            purple_conversation_get_title (priv->conv) : NULL;

        g_value_take_string (value, haze_room_title (title, room_name));
    }
    else if (!tp_strdiff (prop, "Description"))
    {
        const gchar *topic = priv->conv != NULL ?
            purple_conv_chat_get_topic (PURPLE_CONV_CHAT (priv->conv)) : NULL;
        g_value_take_string (value, haze_room_description (topic));
    }
    else if (!tp_strdiff (prop, "ConfigurationRetrieved"))
    {
        g_value_set_boolean (value, TRUE);
    }
    else if (!tp_strdiff (prop, "MutableProperties"))
    {
        static const gchar * const none[] = { NULL };

        g_value_set_boxed (value, none);
    }
    else
    {
        /* CanUpdateConfiguration: FALSE */
    }

    g_free (room_name);
}

static void
haze_mu_channel_class_init (HazeMUChannelClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS (klass);
    GParamSpec *param_spec;

    static gboolean properties_mixin_initialized = FALSE;
    static TpDBusPropertiesMixinPropImpl channel_props[] = {
        { "TargetHandleType", "handle-type", NULL },
        { "TargetHandle", "handle", NULL },
        { "TargetID", "target-id", NULL },
        { "ChannelType", "channel-type", NULL },
        { "Interfaces", "interfaces", NULL },
        { "Requested", "requested", NULL },
        { "InitiatorHandle", "initiator-handle", NULL },
        { "InitiatorID", "initiator-id", NULL },
        { NULL }
    };
    static TpDBusPropertiesMixinPropImpl room_props[] = {
        { "RoomName", NULL, NULL },
        { "Server", NULL, NULL },
        { NULL }
    };
    static TpDBusPropertiesMixinPropImpl room_config_props[] = {
        { "Title", NULL, NULL },
        { "Description", NULL, NULL },
        { "ConfigurationRetrieved", NULL, NULL },
        { "CanUpdateConfiguration", NULL, NULL },
        { "MutableProperties", NULL, NULL },
        { NULL }
    };
    static TpDBusPropertiesMixinPropImpl picture_props[] = {
        { "Picture", NULL, NULL },
        { "Actor", NULL, NULL },
        { "ActorHandle", NULL, NULL },
        { "Timestamp", NULL, NULL },
        { "CanSet", NULL, NULL },
        { "SupportedMIMETypes", NULL, NULL },
        { "MinimumHeight", NULL, NULL },
        { "MinimumWidth", NULL, NULL },
        { "RecommendedHeight", NULL, NULL },
        { "RecommendedWidth", NULL, NULL },
        { "MaximumHeight", NULL, NULL },
        { "MaximumWidth", NULL, NULL },
        { "MaximumBytes", NULL, NULL },
        { NULL }
    };
    static TpDBusPropertiesMixinPropImpl member_roles_props[] = {
        { "Roles", NULL, NULL },
        { "Titles", NULL, NULL },
        { NULL }
    };
    static TpDBusPropertiesMixinIfaceImpl prop_interfaces[] = {
        { TP_IFACE_CHANNEL,
          tp_dbus_properties_mixin_getter_gobject_properties,
          NULL,
          channel_props,
        },
        { TP_IFACE_CHANNEL_INTERFACE_ROOM,
          room_props_getter,
          NULL,
          room_props,
        },
        { TP_IFACE_CHANNEL_INTERFACE_ROOM_CONFIG,
          room_props_getter,
          NULL,
          room_config_props,
        },
        { HAZE_IFACE_CHANNEL_INTERFACE_PICTURE,
          picture_props_getter,
          NULL,
          picture_props,
        },
        { HAZE_IFACE_CHANNEL_INTERFACE_MEMBER_ROLES,
          member_roles_props_getter,
          NULL,
          member_roles_props,
        },
        { NULL }
    };

    g_type_class_add_private (klass, sizeof (HazeMUChannelPrivate));

    object_class->get_property = haze_mu_channel_get_property;
    object_class->set_property = haze_mu_channel_set_property;
    object_class->constructed = haze_mu_channel_constructed;
    object_class->dispose = haze_mu_channel_dispose;

    g_object_class_override_property (object_class, PROP_OBJECT_PATH,
        "object-path");
    g_object_class_override_property (object_class, PROP_CHANNEL_TYPE,
        "channel-type");
    g_object_class_override_property (object_class, PROP_HANDLE_TYPE,
        "handle-type");
    g_object_class_override_property (object_class, PROP_HANDLE,
        "handle");
    g_object_class_override_property (object_class, PROP_CHANNEL_DESTROYED,
        "channel-destroyed");
    g_object_class_override_property (object_class, PROP_CHANNEL_PROPERTIES,
        "channel-properties");

    param_spec = g_param_spec_object ("connection", "HazeConnection object",
        "Haze connection object that owns this IM channel object.",
        HAZE_TYPE_CONNECTION,
        G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_CONNECTION, param_spec);

    param_spec = g_param_spec_boxed ("interfaces", "Extra D-Bus interfaces",
        "Additional Channel.Interface.* interfaces",
        G_TYPE_STRV,
        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_INTERFACES, param_spec);

    param_spec = g_param_spec_string ("target-id", "Other person's username",
        "The username of the other person in the conversation",
        NULL,
        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_TARGET_ID, param_spec);

    param_spec = g_param_spec_boolean ("requested", "Requested?",
        "True if this channel was requested by the local user",
        FALSE,
        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_REQUESTED, param_spec);

    param_spec = g_param_spec_uint ("initiator-handle", "Initiator's handle",
        "The contact who initiated the channel",
        0, G_MAXUINT32, 0,
        G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_INITIATOR_HANDLE,
        param_spec);

    param_spec = g_param_spec_string ("initiator-id", "Initiator's ID",
        "The string obtained by inspecting the initiator-handle",
        NULL,
        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
    g_object_class_install_property (object_class, PROP_INITIATOR_ID,
        param_spec);


    if (!properties_mixin_initialized)
    {
        properties_mixin_initialized = TRUE;
        klass->properties_class.interfaces = prop_interfaces;
        tp_dbus_properties_mixin_class_init (object_class,
            G_STRUCT_OFFSET (HazeMUChannelClass, properties_class));

        tp_message_mixin_init_dbus_properties (object_class);

        tp_group_mixin_class_init(object_class,
            G_STRUCT_OFFSET(HazeMUChannelClass, group_class),
            haze_mu_channel_add_member, haze_mu_channel_remove_member);

        tp_group_mixin_init_dbus_properties (object_class);
        tp_group_mixin_class_allow_self_removal (object_class);
    }
}

static void
haze_mu_channel_init (HazeMUChannel *self)
{
    self->priv = G_TYPE_INSTANCE_GET_PRIVATE (self, HAZE_TYPE_MU_CHANNEL,
                                              HazeMUChannelPrivate);
}

static void
join_through_prpl (PurpleAccount *account, const char *room_name)
{
    PurpleConnection *gc = purple_account_get_connection (account);
    PurplePluginProtocolInfo *prpl_info = PURPLE_PLUGIN_PROTOCOL_INFO (gc->prpl);
    GHashTable *components;

    if (prpl_info->chat_info_defaults == NULL)
        return;

    components = prpl_info->chat_info_defaults (gc, room_name);
    serv_join_chat (gc, components);
    g_hash_table_destroy (components);
}

void
haze_mu_channel_start (HazeMUChannel *self)
{
    const char *recipient;
    HazeMUChannelPrivate *priv = self->priv;
    TpHandleRepoIface *contact_handles;
    TpBaseConnection *base_conn = (TpBaseConnection *) priv->conn;

    contact_handles = tp_base_connection_get_handles (base_conn,
        TP_HANDLE_TYPE_CONTACT);
    recipient = tp_handle_inspect(contact_handles, priv->handle);
    priv->conv = purple_find_conversation_with_account(
        PURPLE_CONV_TYPE_CHAT, recipient, priv->conn->account);

    if (haze_room_needs_join (priv->conv != NULL, priv->conv != NULL
            && purple_conv_chat_has_left (PURPLE_CONV_CHAT (priv->conv))))
    {
        /* Only the prpl knows the chat id; a bare conversation has none */
        join_through_prpl (priv->conn->account, recipient);
        priv->conv = purple_find_conversation_with_account(
            PURPLE_CONV_TYPE_CHAT, recipient, priv->conn->account);
    }

    if (!priv->conv)
    {
        priv->conv = purple_conversation_new (
            PURPLE_CONV_TYPE_CHAT, priv->conn->account, recipient);
    }
}

PurpleConversation *
haze_mu_channel_get_conversation (HazeMUChannel *self)
{
    return self->priv->conv;
}

/* The member libpurple names `who` in this chat: the prpl's real name for
 * them, if it has one. A member named so keeps `who` as their alias. */
static TpHandle
_member_handle (HazeMUChannel *self, const char *who)
{
    HazeMUChannelPrivate *priv = self->priv;
    TpHandleRepoIface *contact_handles = tp_base_connection_get_handles (
        (TpBaseConnection *) priv->conn, TP_HANDLE_TYPE_CONTACT);
    PurpleConnection *gc = purple_account_get_connection (priv->conn->account);
    PurplePluginProtocolInfo *prpl_info =
        gc != NULL ? PURPLE_PLUGIN_PROTOCOL_INFO (gc->prpl) : NULL;
    /* The prpl names the members while joining, before the channel holds
     * the conversation it joins */
    PurpleConversation *conv = priv->conv != NULL ? priv->conv
        : purple_find_conversation_with_account (PURPLE_CONV_TYPE_CHAT,
            tp_handle_inspect (contact_handles, priv->handle),
            priv->conn->account);
    gchar *real_name = NULL;
    const gchar *id;
    TpHandle handle;

    if (conv != NULL && prpl_info != NULL
        && prpl_info->get_cb_real_name != NULL)
        real_name = prpl_info->get_cb_real_name (gc,
            purple_conv_chat_get_id (PURPLE_CONV_CHAT (conv)), who);

    id = haze_room_member_id (who, real_name);
    handle = tp_handle_ensure (contact_handles, id, NULL, NULL);
    if (handle != 0 && id != who)
        tp_handle_set_qdata (contact_handles, handle,
            haze_member_nickname_quark (), g_strdup (who), g_free);

    g_free (real_name);
    return handle;
}

/* The name a member wrote under, as libpurple knows it */
static const gchar *
_sender_nickname (HazeMUChannel *self, const char *who)
{
    PurpleConversation *conv = self->priv->conv;
    PurpleConvChatBuddy *member =
        purple_conv_chat_cb_find (PURPLE_CONV_CHAT (conv), who);
    PurpleBuddy *buddy =
        purple_find_buddy (purple_conversation_get_account (conv), who);

    return haze_sender_nickname (who, member ? member->alias : NULL,
        buddy ? purple_buddy_get_alias_only (buddy) : NULL);
}

static TpMessage *
_make_message (HazeMUChannel *self, HazeMessageRoute route, const char *token,
    char *text_plain, PurpleMessageFlags flags, time_t mtime)
{
    TpBaseConnection *base_conn = (TpBaseConnection *) self->priv->conn;
    TpMessage *message = tp_cm_message_new (base_conn, 2);
    TpChannelTextMessageType type = TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL;
    time_t now = time (NULL);

    if (flags & PURPLE_MESSAGE_AUTO_RESP)
        type = TP_CHANNEL_TEXT_MESSAGE_TYPE_AUTO_REPLY;
    else if (purple_message_meify (text_plain, -1))
        type = TP_CHANNEL_TEXT_MESSAGE_TYPE_ACTION;

    tp_message_set_uint32 (message, 0, "message-type", type);

    if (flags & PURPLE_MESSAGE_DELAYED)
        tp_message_set_boolean (message, 0, "scrollback", TRUE);

    /* As in HazeIMChannel: notices are stored without a notification */
    if (haze_message_route_is_silent (route))
        tp_message_set_boolean (message, 0, "silent", TRUE);

    if (mtime)
        tp_message_set_int64 (message, 0, "message-sent", mtime);

    tp_message_set_int64 (message, 0, "message-received", now);

    /* As for private chats: the prpl's token for the message shown */
    if (token != NULL)
        tp_message_set_string (message, 0, "message-token", token);

    /* Body */
    tp_message_set_string (message, 1, "content-type", "text/plain");
    tp_message_set_string (message, 1, "content", text_plain);

    return message;
}

static TpMessage *
_make_delivery_report (HazeMUChannel *self, char *text_plain)
{
  TpBaseConnection *base_conn = (TpBaseConnection *) self->priv->conn;
  TpMessage *report = tp_cm_message_new (base_conn, 2);

  /* "MUST be the intended recipient of the original message" */
  tp_cm_message_set_sender (report, self->priv->handle);
  tp_message_set_uint32 (report, 0, "message-type",
      TP_CHANNEL_TEXT_MESSAGE_TYPE_DELIVERY_REPORT);
  /* FIXME: we don't know that the failure is temporary */
  tp_message_set_uint32 (report, 0, "delivery-status",
      TP_DELIVERY_STATUS_TEMPORARILY_FAILED);

  /* Put libpurple's localized human-readable error message both into the debug
   * info field in the header, and as the delivery report's body.
   */
  tp_message_set_string (report, 0, "delivery-error-message", text_plain);
  tp_message_set_string (report, 1, "content-type", "text/plain");
  tp_message_set_string (report, 1, "content", text_plain);

  return report;
}

void
haze_mu_channel_receive (HazeMUChannel *self, const char *token,
    const HazeReplyLink *reply, const char *who, const char *xhtml_message,
    PurpleMessageFlags flags, time_t mtime)
{
    HazeMUChannelPrivate *priv = self->priv;
    TpBaseConnection *conn = (TpBaseConnection *) (priv->conn);
    gchar *with_placeholders, *line_broken, *text_plain;
    GPtrArray *attachments = haze_attachments_new ();
    HazeMediaSink media = haze_received_media (attachments,
        priv->conn->save_to_gallery);
    TpHandle handle = _member_handle (self, who);
    HazeMessageRoute route = haze_message_route (flags);

    /* As in HazeIMChannel: media is saved, goes with the message and leaves
     * a line in its place; purple_markup_strip_html would drop <img>. */
    with_placeholders = haze_markup_save_media (xhtml_message, &media);
    /* Replaces newline characters with <br>, which then get turned back into
     * newlines by purple_markup_strip_html (which replaces "\n" with " ")...
     */
    line_broken = purple_strdup_withhtml (with_placeholders);
    g_free (with_placeholders);
    text_plain = purple_markup_strip_html (line_broken);
    g_free (line_broken);

    switch (route)
    {
    /* As in HazeIMChannel: own messages from another device are received
     * from the self handle, not scrollback, which commhistoryd never stores */
    case HAZE_MESSAGE_ROUTE_RECEIVED:
    case HAZE_MESSAGE_ROUTE_REMOTE_SENT:
    case HAZE_MESSAGE_ROUTE_NOTICE:
    {
        TpMessage *message = _make_message (self, route, token, text_plain,
            flags, mtime);

        tp_cm_message_set_sender (message, haze_message_route_sender (route,
            tp_base_connection_get_self_handle (conn), handle));
        tp_message_set_string (message, 0, "sender-nickname",
            _sender_nickname (self, who));
        haze_message_set_reply (message, reply);
        haze_message_add_attachments (message, attachments);
        tp_message_mixin_take_received ((GObject *) self, message);
        break;
    }
    case HAZE_MESSAGE_ROUTE_LOCAL_ECHO:
        /* Do nothing: the message mixin emitted sent for us. */
        break;
    case HAZE_MESSAGE_ROUTE_DELIVERY_ERROR:
        tp_message_mixin_take_received ((GObject *) self,
            _make_delivery_report (self, text_plain));
        break;
    case HAZE_MESSAGE_ROUTE_IGNORED:
    default:
    {
        gchar *summary = haze_message_summary (text_plain, flags);

        DEBUG ("channel %u: ignoring %s", self->priv->handle, summary);
        g_free (summary);
    }
    }

    g_free (text_plain);
    g_ptr_array_unref (attachments);
}

void
haze_mu_channel_add_users (HazeMUChannel *self, GList *cbuddies,
    gboolean new_arrivals)
{
    HazeMUChannelPrivate *priv = self->priv;
    TpIntset *add_set = tp_intset_new();

    for (; cbuddies; cbuddies = cbuddies->next)
    {
        PurpleConvChatBuddy *buddy = cbuddies->data;
        TpHandle handle = _member_handle (self, buddy->name);

        if (handle)
            tp_intset_add(add_set, handle);
    }

    tp_group_mixin_change_members(G_OBJECT(self), NULL, add_set, NULL, NULL,
        NULL, priv->handle, TP_CHANNEL_GROUP_CHANGE_REASON_NONE);
    haze_mu_channel_member_roles_changed (self);

    tp_intset_destroy(add_set);
}

void
haze_mu_channel_remove_users(HazeMUChannel *self, GList *users)
{
    HazeMUChannelPrivate *priv = self->priv;
    TpIntset *remove_set = tp_intset_new();

    for (; users; users = users->next)
    {
        const char *user = users->data;
        TpHandle handle = _member_handle (self, user);

        if (handle)
            tp_intset_add(remove_set, handle);
    }

    tp_group_mixin_change_members(G_OBJECT(self), NULL, NULL, remove_set, NULL,
        NULL, priv->handle, TP_CHANNEL_GROUP_CHANGE_REASON_NONE);
    haze_mu_channel_member_roles_changed (self);

    tp_intset_destroy(remove_set);
}

void
haze_mu_channel_pending_messages_removed (HazeMUChannel *self,
                                          const GArray *ids)
{
    PurpleConversation *conv = self->priv->conv;
    HazeConversationUiData *ui_data = PURPLE_CONV_GET_HAZE_UI_DATA (conv);

    if (ui_data->chat_active)
        purple_conversation_update(conv, PURPLE_CONV_UPDATE_UNSEEN);
}

void
haze_mu_channel_title_changed (HazeMUChannel *self)
{
    static const gchar * const changed[] = { "Title", NULL };

    tp_dbus_properties_mixin_emit_properties_changed (G_OBJECT (self),
        TP_IFACE_CHANNEL_INTERFACE_ROOM_CONFIG, changed);
}

void
haze_mu_channel_member_roles_changed (HazeMUChannel *self)
{
    static const gchar * const changed[] = { "Roles", "Titles", NULL };

    tp_dbus_properties_mixin_emit_properties_changed (G_OBJECT (self),
        HAZE_IFACE_CHANNEL_INTERFACE_MEMBER_ROLES, changed);
}

void
haze_mu_channel_picture_changed (HazeMUChannel *self)
{
    static const gchar * const changed[] = { "Picture", NULL };

    tp_dbus_properties_mixin_emit_properties_changed (G_OBJECT (self),
        HAZE_IFACE_CHANNEL_INTERFACE_PICTURE, changed);
}

void
haze_mu_channel_description_changed (HazeMUChannel *self)
{
    static const gchar * const changed[] = { "Description", NULL };

    tp_dbus_properties_mixin_emit_properties_changed (G_OBJECT (self),
        TP_IFACE_CHANNEL_INTERFACE_ROOM_CONFIG, changed);
}

/* An edited message: commhistoryd replaces the one with this token in place,
 * as the message is silent. */
void
haze_mu_channel_receive_edit (HazeMUChannel *self, const char *sender,
    const char *token, const char *text)
{
    TpBaseConnection *conn = (TpBaseConnection *) self->priv->conn;
    TpHandle handle = (sender != NULL && sender[0] != '\0')
        ? _member_handle (self, sender) : 0;
    TpMessage *message = tp_cm_message_new (conn, 2);

    tp_cm_message_set_sender (message,
        handle != 0 ? handle : tp_base_connection_get_self_handle (conn));
    tp_message_set_uint32 (message, 0, "message-type",
        TP_CHANNEL_TEXT_MESSAGE_TYPE_NORMAL);
    tp_message_set_string (message, 0, "supersedes", token);
    tp_message_set_string (message, 0, "message-token", token);
    tp_message_set_boolean (message, 0, "silent", TRUE);
    tp_message_set_int64 (message, 0, "message-received", time (NULL));
    tp_message_set_string (message, 1, "content-type", "text/plain");
    tp_message_set_string (message, 1, "content", text);
    tp_message_mixin_take_received ((GObject *) self, message);
}

/* A member's reaction to the message with this token, or ours made on any
 * device (no reactor), or its taking away (no emoji); line is the token of
 * the line telling of it, if any. */
void
haze_mu_channel_receive_reaction (HazeMUChannel *self, const char *reactor,
    const char *line, const char *token, const char *emoji)
{
    TpBaseConnection *conn = (TpBaseConnection *) self->priv->conn;
    gboolean ours = (reactor == NULL || reactor[0] == '\0');
    TpHandle handle = ours ? tp_base_connection_get_self_handle (conn)
        : _member_handle (self, reactor);
    TpMessage *message;

    if (handle == 0)
        return;
    message = tp_cm_message_new (conn, 1);
    tp_cm_message_set_sender (message, handle);
    if (!ours)
        tp_message_set_string (message, 0, "sender-nickname",
            _sender_nickname (self, reactor));
    if (line != NULL)
        tp_message_set_string (message, 0, "message-token", line);
    tp_message_set_int64 (message, 0, "message-received", time (NULL));
    haze_message_set_reaction (message, token, emoji);
    tp_message_mixin_take_received ((GObject *) self, message);
}
