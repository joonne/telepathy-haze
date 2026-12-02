/*
 * read-service.h — tell the protocol when the user read a conversation
 * Copyright © 2026 Jonne Pihlanen
 *
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#ifndef __HAZE_READ_SERVICE_H__
#define __HAZE_READ_SERVICE_H__

#include <gio/gio.h>

/* Listens on the bus for commhistoryd's
 * io.github.sailfish_telepathy.History.ConversationRead(localUid, remoteUid,
 * token) and emits the protocol plugin's "mark-read" signal (tdlib-purple)
 * for the account, so that the sender sees the chat read. */
void haze_read_service_start (GDBusConnection *connection);

#endif
