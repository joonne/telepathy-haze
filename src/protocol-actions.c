/*
 * protocol-actions.c — reactions, edits and replies asked of the protocol
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "config.h"

#include "protocol-actions.h"

#include <libpurple/plugin.h>
#include <libpurple/prpl.h>
#include <libpurple/signals.h>

#include "message-route.h"

static PurplePlugin *
prpl_of (PurpleAccount *account)
{
  return purple_find_prpl (purple_account_get_protocol_id (account));
}

gchar *
haze_protocol_new_token (void)
{
  static guint serial = 0;

  return haze_outgoing_token (g_get_real_time (), ++serial);
}

gboolean
haze_protocol_acts_on (const HazeOutgoingAction *action)
{
  return action->kind == HAZE_OUTGOING_REACTION
      || action->kind == HAZE_OUTGOING_EDIT
      || action->kind == HAZE_OUTGOING_DELETE
      || action->kind == HAZE_OUTGOING_INVALID;
}

gboolean
haze_protocol_act (PurpleAccount *account, const HazeOutgoingAction *action,
    const gchar *text, gchar **token, GError **error)
{
  PurplePlugin *prpl = prpl_of (account);
  gboolean done = FALSE;

  if (action->kind == HAZE_OUTGOING_INVALID)
    {
      g_set_error (error, TP_ERROR, TP_ERROR_INVALID_ARGUMENT,
          "a reaction needs its emoji");
      return FALSE;
    }
  if (prpl != NULL && action->kind == HAZE_OUTGOING_REACTION)
    done = GPOINTER_TO_INT (purple_signal_emit_return_1 (prpl, "send-reaction",
        account, action->target, action->emoji, (guint) action->remove));
  else if (prpl != NULL && action->kind == HAZE_OUTGOING_EDIT && text != NULL)
    done = GPOINTER_TO_INT (purple_signal_emit_return_1 (prpl, "edit-message",
        account, action->target, text));
  else if (prpl != NULL && action->kind == HAZE_OUTGOING_DELETE)
    done = GPOINTER_TO_INT (purple_signal_emit_return_1 (prpl, "delete-message",
        account, action->target));
  if (!done)
    {
      g_set_error (error, TP_ERROR, TP_ERROR_NOT_IMPLEMENTED,
          "the protocol cannot do this here");
      return FALSE;
    }
  *token = haze_protocol_new_token ();
  return TRUE;
}

void
haze_protocol_reply_to (PurpleAccount *account, const gchar *target)
{
  PurplePlugin *prpl = prpl_of (account);

  if (prpl != NULL && target != NULL)
    purple_signal_emit (prpl, "outgoing-reply-to", account, target);
}
