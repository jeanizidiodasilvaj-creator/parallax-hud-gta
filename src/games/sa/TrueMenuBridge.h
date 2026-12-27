// Opens the mod's 3D map from the map of another menu mod, True Menu SA.
//
// This build of the mod is the map alone: True Menu draws the start and pause menus. When the player expands its map,
// the 3D map takes the screen. Back returns to True Menu's pause page.

#pragma once

namespace parallax::sa::true_menu
{
    // Registers the event handlers. The hooks follow on the first frame, after True Menu has installed its own.
    void Install();
}
