/*
 * persistence.c — where libpurple state lives and how accounts are reused
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include "persistence.h"

gchar *
haze_user_dir_path (const gchar *data_home)
{
  return g_build_filename (data_home, "telepathy-haze", NULL);
}

HazeAccountAction
haze_account_action (gboolean stored,
                     gboolean in_use)
{
  if (!stored)
    {
      return HAZE_ACCOUNT_CREATE;
    }

  return in_use ? HAZE_ACCOUNT_REFUSE : HAZE_ACCOUNT_REUSE;
}
