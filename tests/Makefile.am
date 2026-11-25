SUBDIRS = .

if WANT_TWISTED_TESTS
SUBDIRS += twisted
endif

CLEANFILES = haze-testing.log

TESTS = test-message-route test-persistence test-privacy
check_PROGRAMS = $(TESTS)

test_message_route_SOURCES = test-message-route.c
test_persistence_SOURCES = test-persistence.c
test_privacy_SOURCES = test-privacy.c

AM_CFLAGS = \
	-I$(top_srcdir) \
	$(ERROR_CFLAGS) \
	@PURPLE_CFLAGS@ \
	@GLIB_CFLAGS@

LDADD = $(top_builddir)/src/libhaze-pure.la @PURPLE_LIBS@ @GLIB_LIBS@
