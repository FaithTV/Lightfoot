#include "controls.hpp"
#include <array>
#include <cmath>
#include <sstream>
#include <vector>

using Bind = Input::Bind;
using Axis = sf::Joystick::Axis;
using Key = sf::Keyboard::Key;

namespace {
constexpr size_t action_count = static_cast<size_t>(Action::Count);
size_t index(Action a) { return static_cast<size_t>(a); }

// Xbox-style button numbers, which is how SFML sees most pads on Windows.
enum PadButton : unsigned { A = 0, B = 1, X = 2, Y = 3, LB = 4, RB = 5, Back = 6, Start = 7, LS = 8, RS = 9 };

// The remappable bindings: [action][0 = keyboard/mouse, 1 = controller].
std::array<std::array<Bind, 2>, action_count> bindings;

std::array<std::array<Bind, 2>, action_count> defaults() {
  std::array<std::array<Bind, 2>, action_count> d{};
  auto set = [&](Action a, Bind kb, Bind pad) { d[index(a)] = {kb, pad}; };
  // The D-pad reports up as PovY +100 on Windows (the opposite of the sticks).
  set(Action::MoveUp, Bind::key(Key::W), Bind::pad_axis(Axis::PovY, 1));
  set(Action::MoveDown, Bind::key(Key::S), Bind::pad_axis(Axis::PovY, -1));
  set(Action::MoveLeft, Bind::key(Key::A), Bind::pad_axis(Axis::PovX, -1));
  set(Action::MoveRight, Bind::key(Key::D), Bind::pad_axis(Axis::PovX, 1));
  set(Action::Sneak, Bind::key(Key::LControl), Bind::pad_button(LB));
  set(Action::Sprint, Bind::key(Key::LShift), Bind::pad_button(LS));
  // Both triggers share the Z axis: left pulls it positive, right negative.
  set(Action::Throw, Bind::mouse(sf::Mouse::Left), Bind::pad_axis(Axis::Z, -1));
  set(Action::Interact, Bind::key(Key::E), Bind::pad_button(A));
  set(Action::DropLoot, Bind::key(Key::Q), Bind::pad_button(B));
  set(Action::Pause, Bind::key(Key::Escape), Bind::pad_button(Start));
  return d;
}

// Fixed bindings for the menu and testing actions.
const std::vector<Bind> &fixed(Action a) {
  static const std::array<std::vector<Bind>, action_count> table = [] {
    std::array<std::vector<Bind>, action_count> t;
    t[index(Action::Confirm)] = {Bind::key(Key::Enter), Bind::key(Key::Space), Bind::pad_button(A)};
    t[index(Action::Back)] = {Bind::key(Key::Escape), Bind::key(Key::Backspace), Bind::pad_button(B)};
    t[index(Action::MenuUp)] = {Bind::key(Key::Up), Bind::key(Key::W), Bind::pad_axis(Axis::PovY, 1),
                                Bind::pad_axis(Axis::Y, -1)};
    t[index(Action::MenuDown)] = {Bind::key(Key::Down), Bind::key(Key::S), Bind::pad_axis(Axis::PovY, -1),
                                  Bind::pad_axis(Axis::Y, 1)};
    t[index(Action::MenuLeft)] = {Bind::key(Key::Left), Bind::key(Key::A), Bind::pad_axis(Axis::PovX, -1),
                                  Bind::pad_axis(Axis::X, -1)};
    t[index(Action::MenuRight)] = {Bind::key(Key::Right), Bind::key(Key::D), Bind::pad_axis(Axis::PovX, 1),
                                   Bind::pad_axis(Axis::X, 1)};
    t[index(Action::Restart)] = {Bind::key(Key::R), Bind::pad_button(Y)};
    t[index(Action::MainMenu)] = {Bind::key(Key::M), Bind::pad_button(Back)};
    t[index(Action::DebugOverlay)] = {Bind::key(Key::F1)};
    t[index(Action::DebugFastDetect)] = {Bind::key(Key::F2)};
    return t;
  }();
  return table[index(a)];
}

bool is_remappable(Action a) { return index(a) <= index(Action::Pause); }

// Every input bound to an action, remappable or fixed.
template <typename Test> bool any(Action a, Test test) {
  if (is_remappable(a))
    return test(bindings[index(a)][0]) || test(bindings[index(a)][1]);
  for (const Bind &b : fixed(a))
    if (test(b))
      return true;
  return false;
}

bool initialised = false;
void ensure_defaults() {
  if (!initialised) {
    bindings = defaults();
    initialised = true;
  }
}

// The right stick, remembered so letting go of it mid-aim doesn't snap the aim back.
sf::Vector2f last_stick_aim(1.f, 0.f);
float last_stick_amount = 0.5f;

constexpr const char *key_names[] = {
      "A",
      "B",
      "C",
      "D",
      "E",
      "F",
      "G",
      "H",
      "I",
      "J",
      "K",
      "L",
      "M",
      "N",
      "O",
      "P",
      "Q",
      "R",
      "S",
      "T",
      "U",
      "V",
      "W",
      "X",
      "Y",
      "Z",
      "0",
      "1",
      "2",
      "3",
      "4",
      "5",
      "6",
      "7",
      "8",
      "9",
      "Esc",
      "Left Ctrl",
      "Left Shift",
      "Left Alt",
      "Left Win",
      "Right Ctrl",
      "Right Shift",
      "Right Alt",
      "Right Win",
      "Menu",
      "[",
      "]",
      ";",
      ",",
      ".",
      "'",
      "/",
      "Backslash",
      "`",
      "=",
      "-",
      "Space",
      "Enter",
      "Backspace",
      "Tab",
      "Page Up",
      "Page Down",
      "End",
      "Home",
      "Insert",
      "Delete",
      "Num +",
      "Num -",
      "Num *",
      "Num /",
      "Left",
      "Right",
      "Up",
      "Down",
      "Num 0",
      "Num 1",
      "Num 2",
      "Num 3",
      "Num 4",
      "Num 5",
      "Num 6",
      "Num 7",
      "Num 8",
      "Num 9",
      "F1",
      "F2",
      "F3",
      "F4",
      "F5",
      "F6",
      "F7",
      "F8",
      "F9",
      "F10",
      "F11",
      "F12",
      "F13",
      "F14",
      "F15",
      "Pause",
};
}

bool Controls::down(Action a) {
  ensure_defaults();
  return any(a, [](const Bind &b) { return Input::down(b); });
}

bool Controls::pressed(Action a) {
  ensure_defaults();
  return any(a, [](const Bind &b) { return Input::pressed(b); });
}

bool Controls::released(Action a) {
  ensure_defaults();
  return any(a, [](const Bind &b) { return Input::released(b); });
}

sf::Vector2f Controls::move_vector() {
  // The left stick wins if it's being pushed.
  sf::Vector2f stick(Input::pad_axis(Axis::X), Input::pad_axis(Axis::Y));
  float len = std::sqrt(stick.x * stick.x + stick.y * stick.y);
  if (len > 0.f)
    return stick / len;

  sf::Vector2f v(0.f, 0.f);
  if (down(Action::MoveUp)) v.y -= 1.f;
  if (down(Action::MoveDown)) v.y += 1.f;
  if (down(Action::MoveLeft)) v.x -= 1.f;
  if (down(Action::MoveRight)) v.x += 1.f;
  len = std::sqrt(v.x * v.x + v.y * v.y);
  return len > 0.f ? v / len : v;
}

sf::Vector2f Controls::aim_position(const sf::Vector2f &from, float reach) {
  if (!using_gamepad())
    return Input::mouse_position();
  // Right stick: U is left/right and R is up/down on Windows.
  sf::Vector2f stick(Input::pad_axis(Axis::U), Input::pad_axis(Axis::R));
  const float len = std::sqrt(stick.x * stick.x + stick.y * stick.y);
  if (len > 0.f) {
    last_stick_aim = stick / len;
    last_stick_amount = std::min(1.f, len / 100.f);
  }
  return from + last_stick_aim * (reach * last_stick_amount);
}

bool Controls::using_gamepad() { return Input::last_device() == Input::Device::Gamepad; }

Bind Controls::get_binding(Action a, bool pad) {
  ensure_defaults();
  return is_remappable(a) ? bindings[index(a)][pad ? 1 : 0] : Bind{};
}

void Controls::set_binding(Action a, bool pad, const Bind &b) {
  ensure_defaults();
  if (!is_remappable(a))
    return;
  const size_t slot = pad ? 1 : 0;
  Bind &mine = bindings[index(a)][slot];
  // Whoever already had this input gets ours instead.
  for (Action other : remappable)
    if (other != a && bindings[index(other)][slot] == b && b.type != Bind::Type::None)
      bindings[index(other)][slot] = mine;
  mine = b;
}

void Controls::reset_bindings() {
  bindings = defaults();
  initialised = true;
}

std::string Controls::action_name(Action a) {
  switch (a) {
  case Action::MoveUp: return "Move up";
  case Action::MoveDown: return "Move down";
  case Action::MoveLeft: return "Move left";
  case Action::MoveRight: return "Move right";
  case Action::Sneak: return "Sneak (hold)";
  case Action::Sprint: return "Sprint (hold)";
  case Action::Throw: return "Aim / throw coin";
  case Action::Interact: return "Interact";
  case Action::DropLoot: return "Drop loot";
  case Action::Pause: return "Pause";
  case Action::Confirm: return "Confirm";
  case Action::Back: return "Back";
  case Action::Restart: return "Restart";
  case Action::MainMenu: return "Main menu";
  default: return "?";
  }
}

std::string Controls::action_id(Action a) {
  switch (a) {
  case Action::MoveUp: return "move_up";
  case Action::MoveDown: return "move_down";
  case Action::MoveLeft: return "move_left";
  case Action::MoveRight: return "move_right";
  case Action::Sneak: return "sneak";
  case Action::Sprint: return "sprint";
  case Action::Throw: return "throw";
  case Action::Interact: return "interact";
  case Action::DropLoot: return "drop_loot";
  case Action::Pause: return "pause";
  default: return "";
  }
}

std::string Controls::bind_name(const Bind &b) {
  switch (b.type) {
  case Bind::Type::Key:
    return b.code >= 0 && b.code < static_cast<int>(std::size(key_names)) ? key_names[b.code] : "Key " + std::to_string(b.code);
  case Bind::Type::Mouse: {
    static const char *names[] = {"Left click", "Right click", "Middle click", "Mouse 4", "Mouse 5"};
    return b.code >= 0 && b.code < 5 ? names[b.code] : "Mouse " + std::to_string(b.code);
  }
  case Bind::Type::PadButton: {
    static const char *names[] = {"A", "B", "X", "Y", "LB", "RB", "Back", "Start", "Left stick click", "Right stick click"};
    return b.code >= 0 && b.code < 10 ? names[b.code] : "Button " + std::to_string(b.code);
  }
  case Bind::Type::PadAxis: {
    const bool plus = b.sign > 0;
    switch (static_cast<Axis>(b.code)) {
    case Axis::X: return plus ? "Left stick right" : "Left stick left";
    case Axis::Y: return plus ? "Left stick down" : "Left stick up";
    case Axis::Z: return plus ? "Left trigger" : "Right trigger";
    case Axis::U: return plus ? "Right stick right" : "Right stick left";
    case Axis::R: return plus ? "Right stick down" : "Right stick up";
    case Axis::PovX: return plus ? "D-pad right" : "D-pad left";
    case Axis::PovY: return plus ? "D-pad up" : "D-pad down";
    default: return std::string("Axis ") + std::to_string(b.code) + (plus ? "+" : "-");
    }
  }
  default:
    return "(none)";
  }
}

std::string Controls::prompt(Action a) {
  ensure_defaults();
  const bool pad = using_gamepad();
  if (is_remappable(a))
    return bind_name(bindings[index(a)][pad ? 1 : 0]);
  for (const Bind &b : fixed(a))
    if (b.is_pad() == pad)
      return bind_name(b);
  return fixed(a).empty() ? "?" : bind_name(fixed(a).front());
}

std::string Controls::to_text(const Bind &b) {
  switch (b.type) {
  case Bind::Type::Key: return "key:" + std::to_string(b.code);
  case Bind::Type::Mouse: return "mouse:" + std::to_string(b.code);
  case Bind::Type::PadButton: return "padbutton:" + std::to_string(b.code);
  case Bind::Type::PadAxis: return "padaxis:" + std::to_string(b.code) + ":" + std::to_string(b.sign);
  default: return "none";
  }
}

Bind Controls::from_text(const std::string &text) {
  std::istringstream in(text);
  std::string type;
  std::getline(in, type, ':');
  int code = 0, sign = 1;
  char colon = 0;
  in >> code;
  if (in >> colon >> sign) {}
  if (type == "key") return {Bind::Type::Key, code, 1};
  if (type == "mouse") return {Bind::Type::Mouse, code, 1};
  if (type == "padbutton") return {Bind::Type::PadButton, code, 1};
  if (type == "padaxis") return {Bind::Type::PadAxis, code, sign < 0 ? -1 : 1};
  return {};
}
