// The colors of the map, after the radar of the original game: dark green land, tan desert, black roads, white houses
// and slate blue water.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace parallax::sa::baker
{
    // Red, green and blue, 0 to 255.
    struct Color
    {
        float red = 0.0f;
        float green = 0.0f;
        float blue = 0.0f;

        friend constexpr Color operator*(const Color& color, float factor)
        {
            return {color.red * factor, color.green * factor, color.blue * factor};
        }

        friend constexpr Color operator+(const Color& a, const Color& b)
        {
            return {a.red + b.red, a.green + b.green, a.blue + b.blue};
        }
    };

    // From the usual notation, such as 0xF3F2F9.
    constexpr Color Hex(std::uint32_t value)
    {
        return {static_cast<float>((value >> 16) & 255), static_cast<float>((value >> 8) & 255), static_cast<float>(value & 255)};
    }

    constexpr Color Mix(const Color& a, const Color& b, float share)
    {
        return a * (1.0f - share) + b * share;
    }

    // As the video card wants it: 0xAARRGGBB.
    inline std::uint32_t PackColor(const Color& color, std::uint32_t opacity = 255)
    {
        const auto channel = [](float value)
        { return static_cast<std::uint32_t>(std::nearbyint(std::clamp(value, 0.0f, 255.0f))); };
        return opacity << 24 | channel(color.red) << 16 | channel(color.green) << 8 | channel(color.blue);
    }

    // A house, a bridge or a wall: from the side and from above.
    struct Paint
    {
        Color wall;
        Color top;
    };

    namespace palette
    {
        inline constexpr Color kShallow = Hex(0x99AABB);
        inline constexpr Color kMiddle = Hex(0x879BB1);
        inline constexpr Color kDeep = Hex(0x6F89A9);
        inline constexpr Color kAbyss = Hex(0x6F89A9); // far from the land

        // The land, in the order of Zone.
        inline constexpr Color kZones[] = {
            Hex(0x8A8C8A), // city
            Hex(0xA7A5A5), // lot
            Hex(0x707170), // yard
            Hex(0x73997B), // green
            Hex(0x5F7D65), // forest
            Hex(0x91896D), // dry
            Hex(0xD2C298), // desert
            Hex(0xCEC394), // sand
            Hex(0x948A6B), // earth
            Hex(0x9C9A94), // rock
            Hex(0x91886B), // red rock
            Hex(0xB1B07B), // field
        };

        inline constexpr Color kLake = Hex(0x879BB1);
        inline constexpr Color kDeck = Hex(0x707170);
        inline constexpr Color kRoad = Hex(0x0A0A0A);
        inline constexpr Color kLane = Hex(0x2E2E2E);
        inline constexpr Color kHighway = Hex(0x000000);
        inline constexpr Color kHighwayEdge = Hex(0x000000);
        inline constexpr Color kStripe = Hex(0x1E1E1E);
        inline constexpr Color kDirtRoad = Hex(0x5A5139);
        inline constexpr Color kDirtRoadOnSand = Hex(0x6E603F);
        inline constexpr Color kRail = Hex(0xE0DC90);
        inline constexpr Color kSleepers = Hex(0x8A8450);

        inline constexpr Paint kHouse{Hex(0x9A9A9A), Hex(0xFFFFFF)};
        inline constexpr Paint kHouseWithDoor{Hex(0x8A8A8A), Hex(0xEDEDED)};
        inline constexpr Paint kConcrete{Hex(0x8F8F8F), Hex(0xDBDBDB)};
        inline constexpr Paint kSteel{Hex(0x707170), Hex(0xA5A2A5)};
        inline constexpr Paint kBars{Hex(0x6B696B), Hex(0x949494)};
        inline constexpr Paint kWood{Hex(0x6B5A43), Hex(0x948A6B)};

        // The countryside has white and gray roofs, like the towns.
        inline constexpr Paint kRural[] = {{Hex(0xACACAC), Hex(0xF4F4F4)},
                                           {Hex(0x9A9A9A), Hex(0xDBDBDB)},
                                           {Hex(0x8A8A8A), Hex(0xCED4D6)},
                                           {Hex(0x737373), Hex(0xA7A5A5)}};
        inline constexpr Paint kRuralWithDoor{Hex(0x8A8A8A), Hex(0xEDEDED)};
    }
}
