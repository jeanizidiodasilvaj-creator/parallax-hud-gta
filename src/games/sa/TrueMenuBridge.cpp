#include "games/sa/TrueMenuBridge.h"

#include <plugin.h>
#include <safetyhook.hpp>
#include <CAudioEngine.h>
#include <CMenuManager.h>
#include <CPad.h>
#include <eAudioEvents.h>

#include <cstdint>

#include "core/Input.h"
#include "core/Log.h"
#include "games/sa/map/MapScreen.h"

namespace parallax::sa::true_menu
{
    namespace
    {
        // The game's functions. True Menu hooks the first two; this mod goes in front of its hooks.
        constexpr std::uintptr_t kUserInput = 0x57FD70;
        constexpr std::uintptr_t kDrawFrontEnd = 0x57C290;
        constexpr std::uintptr_t kCheckForMenuClosing = 0x576B70;

        // True Menu's own variables, as offsets from the start of TrueMenuSA.asi. They belong to one build of it,
        // which its PE header identifies. Another build would keep them somewhere else.
        constexpr DWORD kTimeDateStamp = 0x6AF64F61;
        constexpr DWORD kImageSize = 0x126000;
        constexpr std::uintptr_t kScreenOffset = 0x105F84;
        constexpr std::uintptr_t kModeOffset = 0x105F5C;

        constexpr int kPauseHome = 0;  // screen: the pause page with the small map
        constexpr int kExpandedMap = 3; // screen: the map the player can move
        constexpr int kPauseMode = 1;   // mode: a game is running (0 is the title screen)

        constexpr std::uint8_t kJump = 0xE9;

        struct State
        {
            int* screen = nullptr;
            const int* mode = nullptr;
            bool done = false;       // the hooks are installed, or never will be
            bool failed = false;     // the 3D map couldn't open this time: True Menu's map stays
            bool swallowing = false; // Back has closed the map and is still held
        };

        constinit State gState;

        SafetyHookInline& UserInputHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        SafetyHookInline& DrawFrontEndHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        SafetyHookInline& MenuClosingHook()
        {
            static SafetyHookInline hook;
            return hook;
        }

        bool BackHeld()
        {
            const CPad* pad = CPad::GetPad(0);
            return input::IsDown(VK_ESCAPE) || input::IsDown(VK_BACK) || pad->NewState.ButtonTriangle != 0 ||
                   pad->NewState.ButtonCircle != 0;
        }

        bool BackPressed()
        {
            const CPad* pad = CPad::GetPad(0);
            return input::Pressed(VK_ESCAPE) || input::Pressed(VK_BACK) ||
                   (pad->NewState.ButtonTriangle != 0 && pad->OldState.ButtonTriangle == 0) ||
                   (pad->NewState.ButtonCircle != 0 && pad->OldState.ButtonCircle == 0);
        }

        void HandleMap()
        {
            if (!BackPressed())
            {
                map_screen::HandleInput();
                return;
            }
            AudioEngine.ReportFrontendAudioEvent(AE_FRONTEND_BACK, 0.0f, 1.0f);
            if (map_screen::GoBack())
            {
                return;
            }
            map_screen::Close();
            *gState.screen = kPauseHome;
            gState.swallowing = true;
        }

        // Replaces CMenuManager::UserInput.
        void __fastcall UserInput(CMenuManager* menu, void*)
        {
            if (map_screen::IsOpen())
            {
                HandleMap();
                return;
            }
            // True Menu must not see the key that closed the map.
            if (gState.swallowing)
            {
                gState.swallowing = BackHeld();
                return;
            }
            UserInputHook().thiscall<void>(menu);

            if (*gState.screen != kExpandedMap || *gState.mode != kPauseMode)
            {
                gState.failed = false;
                return;
            }
            if (!gState.failed)
            {
                gState.failed = !map_screen::Open();
                if (gState.failed)
                {
                    log::Warning("The 3D map couldn't open, so the map of True Menu stays");
                }
            }
        }

        // Replaces CMenuManager::DrawFrontEnd.
        void __fastcall DrawFrontEnd(CMenuManager* menu, void*)
        {
            if (map_screen::IsOpen())
            {
                map_screen::Draw();
                return;
            }
            DrawFrontEndHook().thiscall<void>(menu);
        }

        // Replaces CMenuManager::CheckForMenuClosing.
        void __fastcall CheckForMenuClosing(CMenuManager* menu, void*)
        {
            // Esc belongs to the map while it is open. The game would close the whole menu.
            if (menu->m_bMenuActive && !menu->m_bShutDownFrontEndRequested && !menu->m_bSaveMenuActive &&
                (map_screen::IsOpen() || gState.swallowing))
            {
                menu->m_bStartUpFrontEndRequested = false;
                return;
            }
            map_screen::Close(); // closing the menu saves the settings, and the map has changed one of them
            gState.swallowing = false;
            MenuClosingHook().thiscall<void>(menu);
        }

        bool IsSupportedBuild(const std::uint8_t* base)
        {
            const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
            const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
            return pe->FileHeader.TimeDateStamp == kTimeDateStamp && pe->OptionalHeader.SizeOfImage == kImageSize;
        }

        bool Hook(SafetyHookInline& hook, std::uintptr_t address, void* replacement)
        {
            hook = safetyhook::create_inline(reinterpret_cast<void*>(address), replacement);
            if (!hook)
            {
                log::Error("Couldn't hook 0x{:X}", address);
            }
            return static_cast<bool>(hook);
        }

        void TryToHook()
        {
            auto* base = reinterpret_cast<std::uint8_t*>(GetModuleHandleA("TrueMenuSA.asi"));
            if (!base)
            {
                gState.done = true;
                log::Error("TrueMenuSA.asi isn't loaded, so there is no menu to open the map from");
                return;
            }
            if (!IsSupportedBuild(base))
            {
                gState.done = true;
                log::Error("This is another build of TrueMenuSA.asi than the one this mod was made for");
                return;
            }
            // True Menu comes first: its hooks start with a jump.
            if (*reinterpret_cast<const std::uint8_t*>(kUserInput) != kJump ||
                *reinterpret_cast<const std::uint8_t*>(kDrawFrontEnd) != kJump)
            {
                return;
            }
            gState.done = true;
            gState.screen = reinterpret_cast<int*>(base + kScreenOffset);
            gState.mode = reinterpret_cast<const int*>(base + kModeOffset);
            if (!Hook(MenuClosingHook(), kCheckForMenuClosing, reinterpret_cast<void*>(&CheckForMenuClosing)) ||
                !Hook(DrawFrontEndHook(), kDrawFrontEnd, reinterpret_cast<void*>(&DrawFrontEnd)) ||
                !Hook(UserInputHook(), kUserInput, reinterpret_cast<void*>(&UserInput)))
            {
                UserInputHook() = {};
                DrawFrontEndHook() = {};
                MenuClosingHook() = {};
                return;
            }
            log::Info("Connected to True Menu");
        }
    }

    void Install()
    {
        plugin::Events::gameProcessEvent += []
        {
            if (!gState.done)
            {
                TryToHook();
            }
        };
    }
}
