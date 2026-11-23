/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "screenshooter-global.h"
gchar *screenshooter_after_key (ScreenshotData *sd);
gboolean screenshooter_after_apply (ScreenshotData *sd);
void screenshooter_after_populate (GtkComboBoxText *combo, ScreenshotData *sd, GtkListStore *custom);
