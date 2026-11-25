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

## 2. No message text in debug output (gap 8)
- Scope: remove the body from `im-channel.c` "ignoring message",
  `im-channel-factory.c` `haze_write_conv` and the request stubs (in
  `default_value`, a login code can leak). Audit forwarded `purple/*`
  debug from tdlib-purple and filter it by category or level if it carries
  text.
- Tests: a pure `haze_message_describe(flags, len)` formatter. Assert that
  the output never contains the body.
- Risks: none for the spec. Debug output gets less useful.

## 3. System notices (gaps 2, plus bare `NO_LOG`)
- Scope: route `SYSTEM` and `NO_LOG` (tdlib-purple `getNotificationFlags`)
  to a Normal message from the contact, with `silent` set. CHD drops
  `Notice`, so Normal is the only way the text gets stored.
- Tests: route cases for SYSTEM, NO_LOG and SYSTEM|SEND, and a pure header
  builder.
- Risks: notices show up as if the contact sent them. This needs a decision
  (see Open questions).

## 4. Persistent libpurple user dir (gap 7)
- Scope: use `$XDG_DATA_HOME/telepathy-haze/<account>` instead of
  `mkdtemp`, and keep `HAZE_PERSIST`/debug behaviour. tdlib-purple's
  `last-message-chat*` markers and TDLib's DB then survive restarts.
- Tests: a pure path builder. Manual check on the device.
- Risks: account-name escaping. File permissions must be 0700. TDLib's DB
  location relative to the auth helper.

## 5. Message tokens, dedupe, delivery/read reports, edits (gap 4)
- Scope: give received messages a stable `message-token` (needs the Telegram
  message id: tdlib-purple does not pass it through libpurple, so this needs a
  small tdlib-purple signal or patch). Return a token from `send` and emit
  delivery reports that carry `delivery-token`. Add `supersedes` for edits.
- Tests: token formatting and parsing helpers, and report header builders.
- Risks: this is the largest cross-component change, and it may require us
  to own a tdlib-purple patch.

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
- Risks: CHD stores only text for IM. Attachments need MMS-style parts that
  CHD may ignore.

## 10. Outgoing media / FileTransfer channel (gap 5b)
- Risks: the stock Messages app likely offers no IM attachment UI.

## 11. MUC: groups, supergroups, channels (gap 1)
- Scope: a ROOM handle repo, `write_chat`, a Text channel per chat, and
  member handles. Maemo Leste commits 33cd596..cc265b7 are the starting
  point (all but the scrollback marking).
- Risks: CHD group/room support for non-ring accounts and Messages UI
  support. This is the largest change.

## Open questions
- Should we keep a Haze fork long term (upstream has been dead since 2013)
  or write a dedicated Telegram CM, for example a TDLib-native CM or
  telepathy-morse? MUC, media and tokens all want data that libpurple hides.
- How should notices be presented: as a contact message, or not at all?
- Should we rebase on Maemo Leste's `maemo/excalibur` (0.8.1 + MUC +
  per-channel ui_ops) instead of 0.8.0?
