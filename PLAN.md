# Haze for Sailfish: increment plan

Branch `sailfish` = tag `telepathy-haze-0.8.0` (identical to the pinned
tarball except the git-generated ChangeLog) + the Jolla fall-through
comment patch already carried in packaging.

Consumers to stay compatible with:
commhistory-daemon `src/textchannellistener.cpp` (cited as CHD below) and the
Telepathy Messages interface.

CHD behaviour every increment depends on:
- A received message whose `message-sender` is the connection self handle is
  stored as Outbound and marked read (`handleReceivedMessage`).
- `scrollback` messages go through `addEvents(..., true)`, which only adds
  them to the model. They are never written to the database.
- `Notice` messages are dropped unless they are voicemail.
- A delivery report with an empty `message-token` fails and is dropped.
- `supersedes` replaces the stored event that has the same token.
- `silent` suppresses the notification.

Lint: `make -C tests lint` runs clang-tidy (`.clang-tidy`, WarningsAsErrors)
on the pure helpers and their tests.

Test harness: the GTest programs in `tests/` (`make check`) run inside the
Sailfish SDK build shell (i486 target natively, aarch64 under sb2/qemu). The
twisted suite cannot run here for two reasons. Our libpurple is built
without prpls, and the suite needs prpl-jabber. The 0.8.0 tests are also
Python 2.
Logic is pulled out into pure helpers that only need GLib and libpurple
headers. The GObject/Telepathy edges stay thin and are build-checked.

## 1. Own messages from other devices (gap 3) — DONE
- Scope: `PURPLE_MESSAGE_SEND|REMOTE_SEND` is emitted as a received message
  whose sender is the self handle and that has no `scrollback` flag. A plain
  `SEND` (local echo) is still ignored.
- Files: `src/message-route.[ch]` (pure: flags to route, route to sender),
  `src/im-channel.c`, `src/Makefile.am`, `tests/`.
- Tests: route table and sender selection (7 GTest cases).
- Risks: Maemo Leste's fork does the same thing, but it uses
  `tp_handle_ensure(who)` plus `scrollback`. tdlib-purple's `who` is the
  self display name, so that would create a bogus contact, and CHD would not
  persist the message. We use the self handle instead. Without tokens
  (step 5), history that gets fetched again can store duplicates.

## 2. No message text in debug output (gap 8) — DONE
- Scope: Haze's own "ignoring message" lines in `im-channel.c` and
  `im-channel-factory.c` now log only "N-byte message, flags 0x..".
  The `default_value` line, which can carry a login code, is removed from
  the request stubs.
- libpurple/prpl debug (`purple/*`) used to be pushed into the
  TpDebugSender in every case. Its cache keeps recent messages for D-Bus
  `GetMessages`. tdlib-purple logs entered login codes at misc level. That
  output now goes nowhere unless `HAZE_DEBUG=purple` is set (g_log, as
  before) or a debug client has enabled the sender.
- Files: `src/privacy.[ch]` (pure), `src/debug.c`, `src/im-channel.c`,
  `src/im-channel-factory.c`, `src/request.c`, and a new `libhaze-pure.la`
  convenience library shared with `tests/`.
- Tests: summary format (including NULL text), and the purple-debug
  destination table (5 GTest cases).
- Left as is: `notify.c` (prpl notices and userinfo text),
  `connection-mail.c` (email subjects), and alias and contact ids in
  aliasing and contact-list. These are PII but not message text. Revisit if
  tdlib-purple routes chat content through `purple_notify_*`.

## 3. Persistent libpurple user dir (gap 7) — DONE
- Scope: the libpurple user dir is `$XDG_DATA_HOME/telepathy-haze`
  (default `~/.local/share/telepathy-haze`), created or reset to 0700 and
  kept on exit. `HAZE_PERSIST` still only controls process lifetime.
- Accounts: a connection reuses the `PurpleAccount` that was loaded from
  `accounts.xml` or kept from an earlier connection. It is refused only
  while another live connection holds the account. On finalize the
  account is released instead of deleted: it is disabled, its notify and
  request handles are closed, its conversations are destroyed and
  `ui_data` is cleared. Its settings (tdlib-purple's
  `last-message-chat*`), buddies and icons survive. At startup every
  stored account is disabled, so libpurple never connects one without a
  connection, even after a crash. Options missing from the parameters are
  reset to the prpl default rather than inherited. A reused account whose
  stored status is online is not connected twice.
- Secrets: `remember_password` is forced FALSE, so libpurple never writes
  `<password>`. A password from the parameters (or NULL) replaces any
  stale one. libpurple writes files 0600. Stored in plaintext: the
  username (phone number), prpl options and per-chat markers, the buddy
  list (contact names and ids) and buddy icons.
- Files: `src/persistence.[ch]` (pure), `src/main.c`, `src/connection.c`,
  `src/contact-list.c` (comment only). Dead `src/util.[ch]` removed.
- Tests: user-dir path and the create/reuse/refuse table (4 GTest cases),
  plus an aarch64 smoke run on a private session bus covering reconnect
  in the same process, a duplicate while live, a restart, and a second
  account.
- Not handled: removing an account in Settings leaves its entry in
  `accounts.xml`, its blist entries, and TDLib's DB in
  `~/.local/share/tdlib/<phone>`. Haze never learns about the removal.
  The `sailfish-account-telegram` package or the login helper should clean
  up, or Haze could prune at startup against Mission Control's account
  list.

## 4. System notices (gap 2, plus bare `NO_LOG`) — DONE
- Scope: tdlib-purple writes its notices through `getNotificationFlags`,
  which gives `SYSTEM`, or `NO_LOG`, or `ERROR` (with `NO_LOG`); direction
  flags are dropped. `SYSTEM` or `NO_LOG` without `NO_LINKIFY` now become a
  Normal message from the contact with `silent` set. CHD drops `Notice`
  but stores a silent Normal message like any other (`addEvents`) and only
  skips the notification (`message.isSilent()`). libpurple core status
  chatter carries `SYSTEM|NO_LINKIFY` and stays ignored. `ERROR` keeps the
  delivery-report route. A zero mtime (used for NO_LOG notices) no
  longer becomes `message-sent` 1970.
- Categories, decided against tdlib-purple 2681f09 (IM chats only; group
  chats wait for MUC):
  - Shown: service content tdlib-purple cannot render ("Unsupported
    message type messagePoll / messagePinMessage / messageLocation /
    messageContact / messageDice / ...", stories as "id N"), call notices
    ("Call ended (...): call missed / declined / hung up", "Received
    incoming call, but calls are not supported", call state and failure),
    send failures ("Failed to send message: ...", flagged SYSTEM, not
    ERROR), self-destructing and secret file warnings, sticker and file
    display errors, and the pending secret chat notice (NO_LOG).
  - Shown, but noisy: media progress ("Downloading photo", "Requesting ...
    download", "Ignoring ... download", "Converting sticker"). Until step 9
    these are the only trace of a photo or file. Also "Future messages in
    this conversation will be shown in a different tab", once per new
    contact. Filtering them needs a flag from tdlib-purple (it can be
    folded into the step 5 patch), because Haze will not match translated
    text.
  - Dropped: libpurple core `SYSTEM|NO_LINKIFY` ("X is now known as Y";
    room joins and parts) and all chat-conversation notices (no MUC yet).
    Typing is chat state, not a message. libpurple 2.x core writes no
    buddy status lines into IM conversations.
  - Delivery report (unchanged, so CHD drops them until tokens): libpurple
    "Unable to send message" and tdlib-purple "Failed to fetch earlier
    messages".
- Files: `src/message-route.[ch]` (NOTICE route, `is_silent`,
  `has_sent_time`) and `src/im-channel.c`.
- Tests: 9 new or changed message-route cases (16 in total).
- Risks: notices show as if the contact wrote them. CHD leaves silent
  events unread, so the unread count can still rise. Xfer notices from
  libpurple `ft.c` (plain `SYSTEM`) would show, but Haze starts no xfers
  yet.

## 4b. Placeholder for inline images — DONE
- Problem found on device: tdlib-purple shows photos and stickers as
  `<img id=N>` (purple_imgstore) plus an optional caption.
  `purple_markup_strip_html` drops the tag, so a photo without a caption,
  received or sent from another device, became an empty message.
- Scope: before stripping, replace every `<img ...>` tag (case-insensitive,
  `id=` or `src=`) with `[image]`, in place. The caption and any
  "Forwarded from" or reply-quote lines keep their position, e.g.
  "[image]\ncaption". This applies to every route that builds a body.
- Wording: photos and stickers produce identical markup, so the
  placeholder must not claim either one. The bracket style matches
  tdlib-purple's own "[photo]" and "[sticker]" in quoted replies. Haze
  has no i18n.
- Files: `src/message-body.[ch]` (pure) and `src/im-channel.c`.
- Tests: 6 message-body cases. Lint covers message-body.
- Step 9 replaces the placeholder with real media parts.
- Own pins (finding, no code): tdlib-purple does not skip service
  messages from the user's own account. A `messagePinMessage` arriving as
  `updateNewMessage` goes through `handleIncomingMessage` and
  `showMessage` (receiving.cpp, default case), then `showMessageText`,
  then `showMessageTextIm`. That writes a SYSTEM notice, which step 4
  delivers. A pin that creates no service message (pin for me only, or
  any pin state change) arrives as `updateMessageIsPinned`
  (ID 1102848829). tdlib-purple ignores it in
  `PurpleTdClient::processUpdate` (td-client.cpp, `default:` "Incoming
  update: ignorig ID=%d"). To confirm on the device, run with
  `HAZE_DEBUG=purple` and look for that ID versus "Incoming update: new
  message".

## 5a. Message tokens on received messages — DONE
- Side channel: tdlib-purple fork, branch `sailfish` (pinned 2681f09 plus
  a2612d5). It registers a `message-token` signal on its plugin handle,
  `void (PurpleAccount *, const char *token)`. `showMessageTextIm`
  emits it with the token right before each conversation write and with
  NULL right after, using a RAII scope. Haze connects to the signal on
  its prpl's plugin handle, keeps the last parsed token on the
  HazeConnection, and sets `message-token` in `_make_message`.
  - Why a signal: libpurple 2.x carries no id in write_im. A
    conversation data key would need the conversation to exist before
    `serv_got_im` creates it, and markup tricks would leak into other UIs
    and logs. The signal is keyed by account and everything runs
    synchronously on the main loop, so concurrent chats cannot
    interleave. A write that never reaches Haze, such as a chat
    conversation, is closed by the NULL.
- Token format: `<chat_id>:<message_id>` for content and
  `<chat_id>:<message_id>:notice` for a notice about that message,
  because one message can yield both (caption plus "Downloading photo").
  Ids are TDLib's decimal int64; chat ids of groups and channels are
  negative. Server message ids are stable across restarts and devices of
  the same account. Writes without a message id (call state, send
  failures, "Future messages…") get no token. Haze accepts any graphic
  ASCII up to 128 bytes, so no text can pass, and never logs tokens.
- Tests: tdlib-purple `unit-tests` (gtest, 4 cases) and Haze
  `test-message-token` (6 cases), plus lint. A runtime check on i486
  showed the signal is registered and connected (no "Signal data …
  not found" in purple debug). Emission with real traffic is unverified.
- tdlib-purple's existing `tests` target no longer compiles against
  TDLib 1.8.35 (API drift in `sendMessage`, `viewMessages`,
  `uploadFile`) and needs C++17 for the current gtest. Out of scope.
- Finding: commhistoryd does not dedupe on `message-token`. Events has
  only a non-unique index on it. `TextChannelListener` looks tokens up
  only for `supersedes` and delivery reports, so a re-sent message
  is stored twice. Using `supersedes` = token for dedupe would rewrite
  the old event, mark it unread and notify again, so that does not
  work either. Today the persistent markers (step 3) prevent
  re-fetches. Real dedupe needs Haze-side memory of recent tokens or a
  commhistoryd change; decide in 5b.
- Not done (later): a "hideable progress notice" flag. Progress notices
  share one `showMessageText` call (and its flags) with the caption,
  so it needs per-part flags in tdlib-purple.

## 5b. Tokens for sent messages, delivery and read reports, edits
- Scope: return a token from `send` (TDLib swaps the temporary id for the
  server id on `updateMessageSendSucceeded`), emit delivery reports that
  carry `delivery-token`, add `supersedes` for edits (`updateMessageContent`),
  and handle send failures as reports for the failed message.
- Risks: CHD's report handling (an empty token is dropped) and the
  dedupe decision above.

## 6. has_focus and read state (gap 6)
- Scope: implement `has_focus` as FALSE until a Telepathy client
  acknowledges the message. On `AcknowledgePendingMessages`, trigger
  tdlib-purple read receipts. Compare with Maemo's "message seen" commits.
- Risks: CHD acknowledges as soon as it stores a message, so "read" would
  mean "stored". Real read state needs a CHD or Messages hook.

## 7. ContactInfo (gap 9)
- Scope: a `ContactInfo` interface that exposes the phone number from
  `purple_notify_userinfo` or blist data.
- Risks: contactsd's mapping for IM accounts and privacy of phone numbers.

## 8. Re-auth input (gap 10)
- Scope: implement `request_input` for code/password by bridging to
  `telegram-tdlib-login` or a SASL-like channel, rather than reconnecting in
  a loop.
- Risks: the UI path (Settings plugin vs. Messages) and leaking secrets.

## 9. Incoming media (gap 5a)
- Scope: xfer UI ops so tdlib-purple downloads files, and `request_action`.
  Map `<img id=N>` imgstore entries to extra message parts or to files plus
  links in the text.
- Risks: CHD stores only text for IM (`textchannellistener.cpp:1205-1225`).
  Attachments need the commhistoryd fork to keep parts in
  `data/<eventId>/`, and stock Messages may not show them for IM events.
- Depends on the rendering gate (P0) in sailfish-telepathy `docs/media.md`.

## 10. Outgoing media / FileTransfer channel (gap 5b)
- Risks: the stock Messages app likely offers no IM attachment UI, and its
  sends are text only (`nemo-qml-plugin-messages/src/conversationchannel.cpp:287-305`).
- Plan: send through a Sailfish share plugin ("Share → Telegram") that hands
  the file to the Text channel. Images go via imgstore as Telegram photos;
  other files go via auto-accepted libpurple file transfers as documents. See
  sailfish-telepathy `docs/media.md`.

## 11. MUC: groups, supergroups, channels (gap 1)
- Scope: a ROOM handle repo, `write_chat`, a Text channel per chat, and
  member handles. Maemo Leste commits 33cd596..cc265b7 are the starting
  point (all but the scrollback marking).
- Risks: CHD group/room support for non-ring accounts and Messages UI
  support. This is the largest change.

## Decisions (2026-11-25)
- Keep the Haze fork for now.
- Rebase onto Maemo Leste `maemo/excalibur` later, before MUC (step 11),
  not now.
- System notices: silent Normal messages from the contact.
- A small tdlib-purple patch for message ids is acceptable (step 5).
