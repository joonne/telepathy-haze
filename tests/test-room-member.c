#include <glib.h>

#include "src/room-member.h"

static void
test_real_name_is_the_id (void)
{
  g_assert_cmpstr (haze_room_member_id ("Ada Lovelace", "id42"), ==, "id42");
}

static void
test_without_a_real_name_the_name_is_the_id (void)
{
  /* a buddy, or ourselves, by their libpurple name */
  g_assert_cmpstr (haze_room_member_id ("id42", NULL), ==, "id42");
}

static void
test_an_empty_real_name_is_no_id (void)
{
  g_assert_cmpstr (haze_room_member_id ("Ada Lovelace", ""), ==,
      "Ada Lovelace");
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/room-member/real-name", test_real_name_is_the_id);
  g_test_add_func ("/room-member/no-real-name",
      test_without_a_real_name_the_name_is_the_id);
  g_test_add_func ("/room-member/empty-real-name",
      test_an_empty_real_name_is_no_id);
  return g_test_run ();
}
