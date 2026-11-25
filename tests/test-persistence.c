#include <glib.h>

#include "src/persistence.h"

static void
test_user_dir_is_under_data_home (void)
{
  gchar *path = haze_user_dir_path ("/home/defaultuser/.local/share");

  g_assert_cmpstr (path, ==,
      "/home/defaultuser/.local/share/telepathy-haze");
  g_free (path);
}

static void
test_unknown_account_is_created (void)
{
  g_assert_cmpint (haze_account_action (FALSE, FALSE),
      ==, HAZE_ACCOUNT_CREATE);
}

static void
test_stored_idle_account_is_reused (void)
{
  g_assert_cmpint (haze_account_action (TRUE, FALSE),
      ==, HAZE_ACCOUNT_REUSE);
}

static void
test_account_in_use_is_refused (void)
{
  g_assert_cmpint (haze_account_action (TRUE, TRUE),
      ==, HAZE_ACCOUNT_REFUSE);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/persistence/user-dir",
      test_user_dir_is_under_data_home);

  g_test_add_func ("/persistence/account/unknown",
      test_unknown_account_is_created);

  g_test_add_func ("/persistence/account/stored",
      test_stored_idle_account_is_reused);

  g_test_add_func ("/persistence/account/in-use",
      test_account_in_use_is_refused);

  return g_test_run ();
}
