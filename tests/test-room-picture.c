#include <glib.h>

#include "src/room-picture.h"

static void
test_jpg_is_jpeg (void)
{
  g_assert_cmpstr (haze_room_picture_type ("jpg"), ==, "image/jpeg");
}

static void
test_png_is_png (void)
{
  g_assert_cmpstr (haze_room_picture_type ("png"), ==, "image/png");
}

static void
test_an_unknown_kind_has_no_type (void)
{
  /* libpurple names what it can't tell "icon" */
  g_assert_cmpstr (haze_room_picture_type ("icon"), ==, "");
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/room-picture/jpg", test_jpg_is_jpeg);
  g_test_add_func ("/room-picture/png", test_png_is_png);
  g_test_add_func ("/room-picture/unknown", test_an_unknown_kind_has_no_type);
  return g_test_run ();
}
