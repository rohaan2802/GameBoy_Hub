#pragma once

#include <SFML/Graphics.hpp>

namespace gameboy::ui {

// Palette traced back to the colours the original submission hard-coded:
// the pink shell (254, 149, 146), the olive pause panel (43, 51, 28) and the
// muted green used for the Resume / Restart labels (134, 157, 91).
struct Theme {
    inline static const sf::Color shell{254, 149, 146};
    inline static const sf::Color shell_shadow{214, 116, 114};
    inline static const sf::Color screen{43, 51, 28};
    inline static const sf::Color screen_deep{31, 38, 20};
    inline static const sf::Color grid_line{58, 70, 38};
    inline static const sf::Color leaf{134, 157, 91};
    inline static const sf::Color leaf_bright{168, 190, 120};
    inline static const sf::Color cream{245, 242, 226};
    inline static const sf::Color ink{28, 33, 20};
    inline static const sf::Color cherry{209, 79, 75};
    inline static const sf::Color gold{214, 178, 76};
    inline static const sf::Color blue{89, 128, 166};
    inline static const sf::Color muted{170, 176, 156};
    inline static const sf::Color correct{106, 170, 100};
    inline static const sf::Color present{201, 180, 88};
    inline static const sf::Color absent{94, 100, 84};
    inline static const sf::Color tile_empty{64, 73, 50};
};

// Shared hit boxes: the renderer and the input handling both read these so a
// drawn button and its clickable area can never drift apart.
namespace layout {
constexpr float kMenuButtonX = 330.f;
constexpr float kMenuButtonWidth = 300.f;
constexpr float kMenuButtonHeight = 58.f;
constexpr float kMenuButtonTop = 196.f;
constexpr float kMenuButtonGap = 74.f;
constexpr int kMenuButtonCount = 4;

constexpr float kCardLeft = 60.f;
constexpr float kCardTop = 150.f;
constexpr float kCardWidth = 260.f;
constexpr float kCardHeight = 340.f;
constexpr float kCardGap = 300.f;

constexpr float kLevelButtonX = 190.f;
constexpr float kLevelButtonWidth = 580.f;
constexpr float kLevelButtonHeight = 60.f;
constexpr float kLevelButtonTop = 210.f;
constexpr float kLevelButtonGap = 78.f;

constexpr float kCategoryButtonX = 300.f;
constexpr float kCategoryButtonWidth = 360.f;
constexpr float kCategoryButtonHeight = 62.f;
constexpr float kCategoryButtonTop = 200.f;
constexpr float kCategoryButtonGap = 84.f;

constexpr float kPauseButtonX = 330.f;
constexpr float kPauseButtonWidth = 300.f;
constexpr float kPauseButtonHeight = 58.f;
constexpr float kPauseResumeY = 270.f;
constexpr float kPauseRestartY = 350.f;

constexpr float kHintButtonX = 760.f;
constexpr float kHintButtonY = 520.f;
constexpr float kHintButtonWidth = 150.f;
constexpr float kHintButtonHeight = 50.f;

constexpr float kHeaderHeight = 40.f;

// The MENU chip drawn at the right end of every game header; 960 - 16 - 86.
constexpr float kMenuChipX = 858.f;
constexpr float kMenuChipY = 7.f;
constexpr float kMenuChipWidth = 86.f;
constexpr float kMenuChipHeight = 26.f;
}  // namespace layout

constexpr unsigned kTitleSize = 76;
constexpr unsigned kHeadingSize = 40;
constexpr unsigned kBodySize = 24;
constexpr unsigned kSmallSize = 18;
constexpr unsigned kTinySize = 15;

}  // namespace gameboy::ui
