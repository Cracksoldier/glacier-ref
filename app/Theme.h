#pragma once

#include "SettingsService.h"

#include <QPalette>

namespace glacier::theme {

// The restrained dark Glacier appearance (spec §3): Qlementine's style with
// the Glacier dark theme (resources/themes/glacier-dark.json), or the
// platform's own style. Applied app-wide and live.

// Remembers the platform style; call once before the first apply().
void rememberSystemStyle();
void apply(SettingsService::Theme theme);
// Fallback colors if the Glacier theme cannot be loaded.
QPalette glacierPalette();
QString glacierThemePath();

} // namespace glacier::theme
