SUBDIRS = .

if WANT_TWISTED_TESTS
SUBDIRS += twisted
endif

CLEANFILES = haze-testing.log

TESTS = test-message-route
check_PROGRAMS = $(TESTS)

test_message_route_SOURCES = \
	test-message-route.c \
	$(top_srcdir)/src/message-route.c \
	$(top_srcdir)/src/message-route.h

AM_CFLAGS = \
	-I$(top_srcdir) \
	$(ERROR_CFLAGS) \
	@PURPLE_CFLAGS@ \
	@GLIB_CFLAGS@

LDADD = @PURPLE_LIBS@ @GLIB_LIBS@
