#ifndef HAZE_PERSISTENCE_H
#define HAZE_PERSISTENCE_H
/*
 * persistence.h — where libpurple state lives and how accounts are reused
 * Copyright © 2026 Jonne Pihlanen
 *
 * Copying and distribution of this file, with or without modification,
 * are permitted in any medium without royalty provided the copyright
 * notice and this notice are preserved.
 */

#include <glib.h>

G_BEGIN_DECLS

gchar *haze_user_dir_path (const gchar *data_home);

typedef enum {
    HAZE_ACCOUNT_CREATE,
    HAZE_ACCOUNT_REUSE,
    HAZE_ACCOUNT_REFUSE,
} HazeAccountAction;

HazeAccountAction haze_account_action (gboolean stored, gboolean in_use);

G_END_DECLS

#endif
