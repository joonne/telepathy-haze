AUTOMAKE_OPTIONS = subdir-objects

SUBDIRS = .

if WANT_TWISTED_TESTS
SUBDIRS += twisted
endif

CLEANFILES = haze-testing.log

check_PROGRAMS = test-media-note test-message-attachments test-message-reaction test-message-reply test-outgoing-action test-received-media test-message-body test-message-route test-message-token \
	test-persistence test-privacy test-room-title test-room-description test-room-picture test-member-role test-room-member test-room-join test-share-request
TESTS = $(check_PROGRAMS) test-codegen-emits-changed.sh
AM_TESTS_ENVIRONMENT = PYTHON='$(PYTHON)'; export PYTHON;
TEST_EXTENSIONS = .sh
SH_LOG_COMPILER = $(SHELL)
EXTRA_DIST = test-codegen-emits-changed.sh emits-changed.xml

test_media_note_SOURCES = test-media-note.c
test_message_attachments_SOURCES = test-message-attachments.c
test_message_attachments_CFLAGS = $(AM_CFLAGS) @TP_GLIB_CFLAGS@
test_message_attachments_LDADD = $(LDADD) @TP_GLIB_LIBS@
test_message_reaction_SOURCES = test-message-reaction.c
test_message_reaction_CFLAGS = $(AM_CFLAGS) @TP_GLIB_CFLAGS@
test_message_reaction_LDADD = $(LDADD) @TP_GLIB_LIBS@
test_message_reply_SOURCES = test-message-reply.c
test_message_reply_CFLAGS = $(AM_CFLAGS) @TP_GLIB_CFLAGS@
test_message_reply_LDADD = $(LDADD) @TP_GLIB_LIBS@
test_outgoing_action_SOURCES = test-outgoing-action.c
test_outgoing_action_CFLAGS = $(AM_CFLAGS) @TP_GLIB_CFLAGS@
test_outgoing_action_LDADD = $(LDADD) @TP_GLIB_LIBS@
test_received_media_SOURCES = test-received-media.c $(top_srcdir)/src/received-media.c
test_received_media_CFLAGS = $(AM_CFLAGS) @TP_GLIB_CFLAGS@
test_received_media_LDADD = $(LDADD) @TP_GLIB_LIBS@
test_message_body_SOURCES = test-message-body.c
test_message_route_SOURCES = test-message-route.c
test_message_token_SOURCES = test-message-token.c
test_persistence_SOURCES = test-persistence.c
test_privacy_SOURCES = test-privacy.c
test_room_title_SOURCES = test-room-title.c
test_room_description_SOURCES = test-room-description.c
test_room_picture_SOURCES = test-room-picture.c
test_member_role_SOURCES = test-member-role.c
test_room_member_SOURCES = test-room-member.c
test_room_join_SOURCES = test-room-join.c
test_share_request_SOURCES = test-share-request.c

AM_CFLAGS = \
	-I$(top_srcdir) \
	$(ERROR_CFLAGS) \
	@PURPLE_CFLAGS@ \
	@GLIB_CFLAGS@

LDADD = $(top_builddir)/src/libhaze-pure.la @PURPLE_LIBS@ @GLIB_LIBS@

# clang-tidy over the pure helpers and their tests only; legacy upstream
# sources are not linted. Configuration: $(top_srcdir)/.clang-tidy.
CLANG_TIDY = clang-tidy
LINT_HELPERS = media-note message-attachments message-reaction message-body message-route message-token persistence privacy \
	received-media room-title room-description room-picture member-role room-member room-join share-request
LINT_FILES = \
	$(LINT_HELPERS:%=$(top_srcdir)/src/%.c) \
	$(LINT_HELPERS:%=$(srcdir)/test-%.c)

lint:
	$(CLANG_TIDY) --quiet \
	  --header-filter='src/($(shell echo $(LINT_HELPERS) | tr " " "|"))\.h$$' \
	  $(LINT_FILES) -- -std=gnu99 -I$(top_srcdir) -I$(top_builddir) \
	  $(subst -I,-isystem ,$(PURPLE_CFLAGS) $(GLIB_CFLAGS) $(TP_GLIB_CFLAGS))

.PHONY: lint
