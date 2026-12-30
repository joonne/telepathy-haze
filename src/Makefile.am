libexec_PROGRAMS = telepathy-haze

man_MANS = telepathy-haze.8

%.8: %.8.in Makefile
	$(AM_V_GEN)sed -e 's,[@]libexecdir[@],@libexecdir@,' < $< > $@

EXTRA_DIST = telepathy-haze.8.in
CLEANFILES = $(man_MANS)

if MEDIA_ENABLED
haze_media_sources = media-backend.c \
                     media-backend.h \
                     media-channel.c \
                     media-channel.h \
                     media-manager.c \
                     media-manager.h \
                     media-stream.c \
                     media-stream.h
else
haze_media_sources =
endif

telepathy_haze_SOURCES = main.c \
                         defines.h \
                         debug.c \
                         debug.h \
                         connection-manager.c \
                         connection-manager.h \
                         connection-aliasing.c \
                         connection-aliasing.h \
                         connection-avatars.c \
                         connection-avatars.h \
                         connection-capabilities.c \
                         connection-capabilities.h \
                         connection-presence.c \
                         connection-presence.h \
                         connection-mail.h \
                         connection-mail.c \
                         connection.c \
                         connection.h \
                         contact-list.c \
                         contact-list.h \
                         conversation-ui.c \
                         conversation-ui.h \
                         im-channel.h \
                         im-channel.c \
                         im-channel-factory.c \
                         im-channel-factory.h \
                         mu-channel-manager.c \
                         mu-channel-manager.h \
                         mu-channel.c \
                         mu-channel.h \
                         notify.c \
                         notify.h \
                         protocol.c \
                         protocol.h \
                         received-media.c \
                         received-media.h \
                         share-service.c \
                         share-service.h \
                         read-service.c \
                         read-service.h \
                         protocol-actions.c \
                         protocol-actions.h \
                         request.c \
                         request.h \
                         $(haze_media_sources)

# Pure helpers without GObject or Telepathy dependencies, shared with the
# unit tests in tests/.
noinst_LTLIBRARIES = libhaze-pure.la
libhaze_pure_la_SOURCES = media-note.c \
                          media-note.h \
                          message-attachments.c \
                          message-attachments.h \
                          message-reaction.c \
                          message-reaction.h \
                          message-reply.c \
                          message-reply.h \
                          outgoing-action.c \
                          outgoing-action.h \
                          message-body.c \
                          message-body.h \
                          message-route.c \
                          message-route.h \
                          message-token.c \
                          message-token.h \
                          persistence.c \
                          persistence.h \
                          privacy.c \
                          privacy.h \
                          room-title.c \
                          room-title.h \
                          room-description.c \
                          room-description.h \
                          room-picture.c \
                          room-picture.h \
                          member-role.c \
                          member-role.h \
                          room-member.c \
                          room-member.h \
                          room-join.c \
                          room-join.h \
                          share-request.c \
                          share-request.h

telepathy_haze_LDADD = $(top_builddir)/extensions/libhaze-extensions.la \
                       libhaze-pure.la

AM_CFLAGS = \
	-I$(top_srcdir) \
	-I$(top_builddir) \
	-DG_LOG_DOMAIN=\"haze\" \
	$(ERROR_CFLAGS) \
	@PURPLE_CFLAGS@ \
	@TP_GLIB_CFLAGS@ \
	@DBUS_GLIB_CFLAGS@ \
	@GLIB_CFLAGS@

AM_LDFLAGS = @PURPLE_LIBS@ @TP_GLIB_LIBS@ @DBUS_GLIB_LIBS@ @GLIB_LIBS@
