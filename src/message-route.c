/*
 * message-route.c — decide what a libpurple message means for Telepathy
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "message-route.h"

HazeMessageRoute
haze_message_route (PurpleMessageFlags flags)
{
  if (flags & PURPLE_MESSAGE_RECV)
    return HAZE_MESSAGE_ROUTE_RECEIVED;

  if (flags & PURPLE_MESSAGE_SEND)
    return (flags & PURPLE_MESSAGE_REMOTE_SEND)
        ? HAZE_MESSAGE_ROUTE_REMOTE_SENT
        : HAZE_MESSAGE_ROUTE_LOCAL_ECHO;

  if (flags & PURPLE_MESSAGE_ERROR)
    return HAZE_MESSAGE_ROUTE_DELIVERY_ERROR;

  return HAZE_MESSAGE_ROUTE_IGNORED;
}

guint
haze_message_route_sender (HazeMessageRoute route,
                           guint self_handle,
                           guint contact_handle)
{
  return (route == HAZE_MESSAGE_ROUTE_REMOTE_SENT)
      ? self_handle
      : contact_handle;
}
