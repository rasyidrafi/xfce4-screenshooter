/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "screenshooter-after.h"
#include "screenshooter-custom-actions.h"
#include <libxfce4ui/libxfce4ui.h>

/* Store a stable target rather than a row index or the last-used CLI action. */
gchar *
screenshooter_after_key (ScreenshotData *sd)
{
  const gchar *id;
  switch (sd->action)
    {
    case SAVE: return g_strdup ("save");
    case CLIPBOARD: return g_strdup ("clipboard");
    case OPEN:
      id = sd->app_info ? g_app_info_get_id (sd->app_info) : NULL;
      return id && *id ? g_strconcat ("app:", id, NULL) : NULL;
    case CUSTOM_ACTION:
      return sd->custom_action_command && *sd->custom_action_command
             && g_strcmp0 (sd->custom_action_command, "none") != 0
             ? g_strconcat ("custom:", sd->custom_action_command, NULL) : NULL;
    default: return NULL;
    }
}

/* With a combo, enumerate choices. Otherwise resolve only the saved target;
 * a deleted application or edited command must never silently select another. */
static gboolean
choices (GtkComboBoxText *combo, ScreenshotData *sd, GtkListStore *custom)
{
  const gchar *key = sd->after_action;
  gboolean found = FALSE;
  if (combo)
    {
      gtk_combo_box_text_append (combo, "ask", _("Ask every time"));
      gtk_combo_box_text_append (combo, "save", _("Save…"));
    }
  else if (g_strcmp0 (key, "save") == 0)
    { sd->action = SAVE; return TRUE; }

#if LIBXFCE4UI_CHECK_VERSION(4, 21, 10)
  if (xfce_clipboard_manager_supports_persistence ())
#else
  if (gdk_display_supports_clipboard_persistence (gdk_display_get_default ()))
#endif
    {
      if (combo) gtk_combo_box_text_append (combo, "clipboard", _("Copy to the clipboard"));
      else if (g_strcmp0 (key, "clipboard") == 0)
        { sd->action = CLIPBOARD; return TRUE; }
    }

  if (combo || g_str_has_prefix (key, "app:"))
    {
      GList *apps = g_app_info_get_all_for_type ("image/png");
      for (GList *l = apps; l; l = l->next)
        {
          GAppInfo *app = l->data;
          const gchar *id = g_app_info_get_id (app);
          if (!id || !*id) continue;
          if (combo)
            {
              gchar *value = g_strconcat ("app:", id, NULL);
              gchar *label = g_strdup_printf (_("Open with: %s"), g_app_info_get_display_name (app));
              gtk_combo_box_text_append (combo, value, label);
              g_free (value); g_free (label);
            }
          else if (g_str_equal (key + 4, id))
            {
              sd->action = OPEN;
              g_set_object (&sd->app_info, app);
              g_free (sd->app);
              sd->app = g_strdup (g_app_info_get_executable (app));
              found = TRUE;
              break;
            }
        }
      g_list_free_full (apps, g_object_unref);
    }
  if (combo || g_str_has_prefix (key, "custom:"))
    {
      GtkTreeIter iter;
      GtkListStore *store = custom;
      if (!store)
        {
          store = gtk_list_store_new (CUSTOM_ACTION_N_COLUMN, G_TYPE_STRING, G_TYPE_STRING);
          screenshooter_custom_action_load (store);
        }
      GtkTreeModel *model = GTK_TREE_MODEL (store);
      for (gboolean valid = gtk_tree_model_get_iter_first (model, &iter); valid;
           valid = gtk_tree_model_iter_next (model, &iter))
        {
          gchar *name, *cmd;
          gtk_tree_model_get (model, &iter, CUSTOM_ACTION_NAME, &name, CUSTOM_ACTION_COMMAND, &cmd, -1);
          if (name && *name && cmd && *cmd)
            {
              if (combo)
                {
                  gchar *value = g_strconcat ("custom:", cmd, NULL);
                  gtk_combo_box_text_append (combo, value, name);
                  g_free (value);
                }
              else if (g_str_equal (key + 7, cmd))
                {
                  sd->action = CUSTOM_ACTION;
                  g_free (sd->custom_action_command); sd->custom_action_command = g_strdup (cmd);
                  g_free (sd->custom_action_name); sd->custom_action_name = g_strdup (name);
                  found = TRUE;
                }
            }
          g_free (cmd); g_free (name);
          if (found) break;
        }
      if (!custom) g_object_unref (store);
    }
  return found;
}

gboolean
screenshooter_after_apply (ScreenshotData *sd)
{
  return sd->after_action && !g_str_equal (sd->after_action, "ask") && choices (NULL, sd, NULL);
}

void
screenshooter_after_populate (GtkComboBoxText *combo, ScreenshotData *sd, GtkListStore *custom)
{
  choices (combo, sd, custom);
  if (!gtk_combo_box_set_active_id (GTK_COMBO_BOX (combo), sd->after_action))
    gtk_combo_box_set_active_id (GTK_COMBO_BOX (combo), "ask");
}
