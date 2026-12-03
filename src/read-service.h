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

/* Read state between Messages and the protocol, both ways:
 * - commhistoryd's io.github.sailfish_telepathy.History.ConversationRead
 *   (localUid, remoteUid, token) becomes the protocol plugin's "mark-read"
 *   signal (tdlib-purple), so that the sender sees the chat read;
 * - the plugin's "message-read" (account, who, token) for a message we sent
 *   becomes a Read delivery report, so that Messages shows it read;
 * - the plugin's "chat-read" (account, token), also for chats read on another
 *   device, becomes ReadElsewhere(token) on the bus, which commhistoryd
 *   marks read;
 * - the plugin's edits ("im-message-edited", "chat-message-edited") become
 *   silent messages superseding the original, which commhistoryd edits in
 *   place, and "message-deleted" becomes MessageDeleted(token) on the bus,
 *   which commhistoryd removes. */
void haze_read_service_start (GDBusConnection *connection);

#endif
