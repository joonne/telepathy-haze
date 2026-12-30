#include <glib.h>

#include "src/member-role.h"

static void
test_a_founder_is_the_owner (void)
{
  g_assert_cmpuint (haze_member_role (PURPLE_CBFLAGS_FOUNDER), ==, 2);
}

static void
test_an_op_is_an_admin (void)
{
  g_assert_cmpuint (haze_member_role (PURPLE_CBFLAGS_OP), ==, 1);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/member-role/founder", test_a_founder_is_the_owner);
  g_test_add_func ("/member-role/op", test_an_op_is_an_admin);
  return g_test_run ();
}
