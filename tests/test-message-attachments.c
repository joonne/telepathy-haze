#include <glib.h>
#include <telepathy-glib/telepathy-glib.h>

#include "src/message-attachments.h"

/* The part's bytes are these. */
static void
assert_content (const GHashTable *part, const gchar *expected, guint length)
{
  const GArray *content = tp_asv_get_boxed (part, "content", DBUS_TYPE_G_UCHAR_ARRAY);

  g_assert_nonnull (content);
  g_assert_cmpmem (content->data, content->len, expected, length);
}

/* A file goes with the message as Telepathy's Messages interface has it: a
 * part with its type, its name as the identifier and its bytes as content,
 * after the text. */
static void
test_attachment_is_a_part_after_the_text (void)
{
  TpMessage *message = tp_client_message_new ();
  GPtrArray *attachments = haze_attachments_new ();
  GBytes *jpeg = g_bytes_new_static ("jpeg", 4);
  const GHashTable *part;

  tp_message_append_part (message);
  tp_message_set_string (message, 1, "content-type", "text/plain");
  tp_message_set_string (message, 1, "content", "Look");
  haze_attachments_add (attachments, "view.jpg", "image/jpeg", jpeg);

  haze_message_add_attachments (message, attachments);

  g_assert_cmpuint (tp_message_count_parts (message), ==, 3);
  part = tp_message_peek (message, 2);
  g_assert_cmpstr (tp_asv_get_string (part, "content-type"), ==, "image/jpeg");
  g_assert_cmpstr (tp_asv_get_string (part, "identifier"), ==, "view.jpg");
  assert_content (part, "jpeg", 4);

  g_bytes_unref (jpeg);
  g_ptr_array_unref (attachments);
  g_object_unref (message);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/message-attachments/part-after-the-text",
      test_attachment_is_a_part_after_the_text);
  return g_test_run ();
}
