// ParallaxHUD for GTA San Andreas: plugin entry point.

#include <plugin.h>
#include <GameVersion.h>

#include "core/Input.h"
#include "core/Log.h"
#include "core/Version.h"
#include "games/sa/Fonts.h"
#include "games/sa/TrueMenuBridge.h"
#include "games/sa/map/MapBaking.h"
#include "games/sa/map/MapScreen.h"

namespace
{
    // Constructed when the game loads the ASI; registers the plugin's event handlers.
    class ParallaxHUD
    {
    public:
        ParallaxHUD()
        {
            parallax::log::Open("ParallaxHUD.log");
            parallax::log::Info("ParallaxHUD {} ({} build)", parallax::kVersion, parallax::kBuildConfiguration);
            parallax::log::Info("Game: {}", plugin::GetGameVersionName());

            // The mod's hooks target the memory addresses of one specific executable. On any other
            // executable they would overwrite unrelated code, so the mod stays inactive there.
            // The supported versions come from the PLUGIN_SGV_* definitions in the project file.
            if (!plugin::IsSupportedGameVersion())
            {
                parallax::log::Warning("This game version is not supported. ParallaxHUD requires GTA SA 1.0 US "
                                       "and stays inactive. A downgrader can convert the game to 1.0 US.");
                return;
            }

            // Hooks and event handlers are installed from here on, only on a supported executable.
            // The keyboard is read at the start of every frame, before the game reads its own, so the game's
            // menus and all the mod's screens see the same key presses in the same frame.
            plugin::Events::gameProcessEvent.before += [] { parallax::input::Update(); };
            // The map alone. The mod's menus, start screen and settings stay off: True Menu has its own.
            parallax::sa::fonts::Install();
            parallax::sa::map_baking::Install();
            parallax::sa::map_screen::Install();
            parallax::sa::true_menu::Install();

            parallax::log::Info("Started (map only, for True Menu)");
        }
    };

    ParallaxHUD gParallaxHUD;
}
