#pragma once
#include "input.hpp"
#include <SFML/System/Vector2.hpp>
#include <string>

// The game's actions. Gameplay code asks about actions and never about keys or
// buttons, so all the bindings (and remapping) live in controls.cpp.
enum class Action {
  // Gameplay: these can be remapped, one keyboard/mouse and one controller binding each.
  MoveUp, MoveDown, MoveLeft, MoveRight,
  Sneak, Sprint,
  Throw, Interact, DropLoot,
  Pause,
  // Menus and testing: fixed, so you can never lock yourself out of the menus.
  Confirm, Back, MenuUp, MenuDown, MenuLeft, MenuRight,
  Restart, MainMenu,
  DebugOverlay, DebugFastDetect, // F1 / F2, for testing
  Count
};

namespace Controls {
  bool down(Action a);     // held
  bool pressed(Action a);  // went down this frame
  bool released(Action a); // went up this frame
  // Which way to move, as a unit vector (or zero). The left stick always works
  // as well as whatever the move actions are bound to.
  sf::Vector2f move_vector();
  // Where the player is aiming. With the mouse that's the cursor. With a pad it's
  // the right stick, as a point up to `reach` pixels away from `from`.
  sf::Vector2f aim_position(const sf::Vector2f &from, float reach);
  bool using_gamepad(); // the pad was the last thing touched

  // --- Remapping ---
  constexpr Action remappable[] = {Action::MoveUp,  Action::MoveDown, Action::MoveLeft, Action::MoveRight,
                                   Action::Sneak,   Action::Sprint,   Action::Throw,    Action::Interact,
                                   Action::DropLoot, Action::Pause};
  Input::Bind get_binding(Action a, bool pad);
  // Binds `b` to `a`. If another action already had it, the two swap.
  void set_binding(Action a, bool pad, const Input::Bind &b);
  void reset_bindings();

  // --- Names, for menus and prompts ---
  std::string action_name(Action a);   // "Sneak"
  std::string action_id(Action a);     // "sneak", used in the settings file
  std::string bind_name(const Input::Bind &b); // "Left Ctrl", "LB", "Right trigger"
  // What to show in a prompt for `a`, for whichever device was used last.
  std::string prompt(Action a);

  // --- Settings file ---
  std::string to_text(const Input::Bind &b); // "key:37", "padbutton:4", "padaxis:2:-1"
  Input::Bind from_text(const std::string &text);
}
