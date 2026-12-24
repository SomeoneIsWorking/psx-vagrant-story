#include "input/controls.h"

#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace vagrant::controls {
namespace {

using namespace psx::input;

// The game gives one button several jobs: Circle draws the weapon, attacks and confirms; Cross opens and pushes, puts
// the weapon away and cancels. Each job a hand looks for elsewhere has a row and keys of its own. The controller keeps
// the original's places, since the game's own pictures of the buttons name them.
constexpr std::array kLayout{
    KeyBinding{"up", "Forward", kButtonUp, {SDL_SCANCODE_W, SDL_SCANCODE_UP}, {kPadUp}},
    KeyBinding{"down", "Backward", kButtonDown, {SDL_SCANCODE_S, SDL_SCANCODE_DOWN}, {kPadDown}},
    KeyBinding{"left", "Left", kButtonLeft, {SDL_SCANCODE_A, SDL_SCANCODE_LEFT}, {kPadLeft}},
    KeyBinding{"right", "Right", kButtonRight, {SDL_SCANCODE_D, SDL_SCANCODE_RIGHT}, {kPadRight}},
    KeyBinding{"attack", "Draw Weapon, Attack", kButtonCircle, {kMouseLeft, SDL_SCANCODE_L}, {kPadEast}},
    KeyBinding{"use", "Open, Push, Put Weapon Away", kButtonCross, {SDL_SCANCODE_F, SDL_SCANCODE_K}, {kPadSouth}},
    KeyBinding{"jump", "Jump", kButtonSquare, {SDL_SCANCODE_SPACE, SDL_SCANCODE_J}, {kPadWest}},
    KeyBinding{"walk", "Walk", kButtonR2, {SDL_SCANCODE_LSHIFT}, {kPadRightTrigger}},
    // The abilities the player put on Circle, Triangle and Square, in the order the game's own screen lists them.
    KeyBinding{"ability_1", "Battle Ability 1", kButtonCircle, {SDL_SCANCODE_1}, {}},
    KeyBinding{"ability_2", "Battle Ability 2", kButtonTriangle, {SDL_SCANCODE_2}, {}},
    KeyBinding{"ability_3", "Battle Ability 3", kButtonSquare, {SDL_SCANCODE_3}, {}},
    KeyBinding{"quick_menu", "Quick Menu", kButtonL2, {SDL_SCANCODE_LCTRL}, {kPadLeftTrigger}},
    KeyBinding{"menu", "Menu", kButtonTriangle, {SDL_SCANCODE_TAB, SDL_SCANCODE_I}, {kPadNorth}},
    KeyBinding{"confirm", "Confirm", kButtonCircle, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"back", "Cancel, Back", kButtonCross, {SDL_SCANCODE_BACKSPACE, kMouseRight}, {}},
    // L1's turn swings the camera to the left, so the view turns right.
    KeyBinding{"turn_left", "Swing Camera Left, Page Back", kButtonL1, {SDL_SCANCODE_Q}, {kPadLeftShoulder}},
    KeyBinding{"turn_right", "Swing Camera Right, Next Page", kButtonR1, {SDL_SCANCODE_E}, {kPadRightShoulder}},
    KeyBinding{"zoom", "Zoom In and Out", kButtonSelect, {SDL_SCANCODE_Z, kWheelUp, kWheelDown}, {kPadBack}},
    KeyBinding{"look", "First Person, Skip Scene", kButtonStart, {SDL_SCANCODE_V}, {kPadStart, kPadRightStick}},
};

// The four faces lie around the right thumb, since all of them are pressed in a fight. A drag turns the camera. The
// command list leads to what the quick menu does, so that one waits under Move Touch Buttons; the left thumb holds it
// while the right one picks.
constexpr std::array kTouch{
    TouchButton{"attack", "sword", kButtonCircle, TouchCorner::BottomRight, 1.1F, 1.5F, 1.5F},
    TouchButton{"jump", "jump", kButtonSquare, TouchCorner::BottomRight, 0.8F, 3.05F, 1.15F},
    TouchButton{"use", "use", kButtonCross, TouchCorner::BottomRight, 2.7F, 1.0F, 1.15F},
    TouchButton{"menu", "bag", kButtonTriangle, TouchCorner::BottomRight, 2.2F, 2.45F, 1.1F},
    TouchButton{"look", "view", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{.id = "quick_menu",
                .icon = "powers",
                .button = kButtonL2,
                .corner = TouchCorner::BottomLeft,
                .x = 0.8F,
                .y = 3.7F,
                .spare = true},
};

} // namespace

KeyLayout keyLayout() {
  return kLayout;
}

TouchLayout touchLayout() {
  return {.buttons = kTouch, .look = true};
}

} // namespace vagrant::controls
