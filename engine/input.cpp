#include "input.hpp"
#include "renderer.hpp"
#include <array>
#include <cmath>
#include <cstdlib>

namespace {
constexpr int key_count = sf::Keyboard::KeyCount;
constexpr int button_count = sf::Mouse::ButtonCount;

std::array<bool, key_count> keys_down{};
std::array<bool, key_count> keys_pressed{};
std::array<bool, key_count> keys_released{};
std::array<bool, button_count> buttons_down{};
std::array<bool, button_count> buttons_pressed{};
std::array<bool, button_count> buttons_released{};
sf::Vector2i mouse_pixel;
bool focused = true;
Input::Device device = Input::Device::KeyboardMouse;

// Gamepad state, polled once a frame.
constexpr unsigned pad_buttons = sf::Joystick::ButtonCount;
constexpr int pad_axes = sf::Joystick::AxisCount;
constexpr float dead_zone = 25.f;  // stick drift below this counts as centred
constexpr float axis_press = 50.f; // an axis pushed past this counts as "pressed"
constexpr float axis_let_go = 35.f; // and has to come back under this to count as let go
int pad = -1;                      // index of the controller in use, -1 = none
std::array<bool, pad_buttons> pad_down{}, pad_was_down{};
std::array<float, pad_axes> axis_value{};
// Per axis and direction (0 = negative, 1 = positive): held now / last frame.
std::array<std::array<bool, 2>, pad_axes> axis_down{}, axis_was_down{};

bool valid_key(sf::Keyboard::Key k) { return k >= 0 && k < key_count; }
bool valid_button(sf::Mouse::Button b) { return b >= 0 && b < button_count; }

void release_keys_and_buttons() {
  for (int i = 0; i < key_count; ++i) {
    if (keys_down[i]) keys_released[i] = true;
    keys_down[i] = false;
  }
  for (int i = 0; i < button_count; ++i) {
    if (buttons_down[i]) buttons_released[i] = true;
    buttons_down[i] = false;
  }
}
}

void Input::begin_frame() {
  keys_pressed.fill(false);
  keys_released.fill(false);
  buttons_pressed.fill(false);
  buttons_released.fill(false);
}

void Input::handle_event(const sf::Event &event) {
  switch (event.type) {
  case sf::Event::KeyPressed:
    if (valid_key(event.key.code) && !keys_down[event.key.code]) {
      keys_down[event.key.code] = true;
      keys_pressed[event.key.code] = true;
    }
    device = Device::KeyboardMouse;
    break;
  case sf::Event::KeyReleased:
    if (valid_key(event.key.code)) {
      keys_down[event.key.code] = false;
      keys_released[event.key.code] = true;
    }
    break;
  case sf::Event::MouseButtonPressed:
    if (valid_button(event.mouseButton.button)) {
      buttons_down[event.mouseButton.button] = true;
      buttons_pressed[event.mouseButton.button] = true;
    }
    device = Device::KeyboardMouse;
    break;
  case sf::Event::MouseButtonReleased:
    if (valid_button(event.mouseButton.button)) {
      buttons_down[event.mouseButton.button] = false;
      buttons_released[event.mouseButton.button] = true;
    }
    break;
  case sf::Event::MouseMoved: {
    const sf::Vector2i moved = sf::Vector2i(event.mouseMove.x, event.mouseMove.y) - mouse_pixel;
    if (std::abs(moved.x) + std::abs(moved.y) > 4) // a real move, not a twitch
      device = Device::KeyboardMouse;
    mouse_pixel = {event.mouseMove.x, event.mouseMove.y};
    break;
  }
  case sf::Event::LostFocus:
    focused = false;
    // Otherwise a key held down while alt-tabbing stays "down" forever.
    Input::release_all();
    break;
  case sf::Event::GainedFocus:
    focused = true;
    break;
  default:
    break;
  }
}

bool Input::key_down(sf::Keyboard::Key key) { return valid_key(key) && keys_down[key]; }
bool Input::key_pressed(sf::Keyboard::Key key) { return valid_key(key) && keys_pressed[key]; }
bool Input::key_released(sf::Keyboard::Key key) { return valid_key(key) && keys_released[key]; }

bool Input::mouse_down(sf::Mouse::Button b) { return valid_button(b) && buttons_down[b]; }
bool Input::mouse_pressed(sf::Mouse::Button b) { return valid_button(b) && buttons_pressed[b]; }
bool Input::mouse_released(sf::Mouse::Button b) { return valid_button(b) && buttons_released[b]; }

sf::Vector2f Input::mouse_position() {
  return Renderer::get_window().mapPixelToCoords(mouse_pixel, Renderer::get_view());
}

bool Input::has_focus() { return focused; }

void Input::release_all() {
  release_keys_and_buttons();
  pad_down.fill(false);
  for (auto &a : axis_down)
    a = {false, false};
}

void Input::poll_gamepad() {
  pad_was_down = pad_down;
  axis_was_down = axis_down;
  // Use the first controller that's plugged in.
  if (pad < 0 || !sf::Joystick::isConnected(static_cast<unsigned>(pad))) {
    pad = -1;
    for (unsigned i = 0; i < sf::Joystick::Count; ++i)
      if (sf::Joystick::isConnected(i)) {
        pad = static_cast<int>(i);
        break;
      }
  }
  if (pad < 0 || !focused) {
    pad_down.fill(false);
    axis_value.fill(0.f);
    for (auto &a : axis_down)
      a = {false, false};
    return;
  }
  const unsigned id = static_cast<unsigned>(pad);
  for (unsigned b = 0; b < pad_buttons; ++b) {
    pad_down[b] = sf::Joystick::isButtonPressed(id, b);
    if (pad_down[b] && !pad_was_down[b])
      device = Device::Gamepad;
  }
  for (int a = 0; a < pad_axes; ++a) {
    const auto axis = static_cast<sf::Joystick::Axis>(a);
    float v = sf::Joystick::hasAxis(id, axis) ? sf::Joystick::getAxisPosition(id, axis) : 0.f;
    if (std::abs(v) < dead_zone)
      v = 0.f;
    axis_value[a] = v;
    for (int side = 0; side < 2; ++side) {
      const float push = side == 1 ? v : -v;
      bool &held = axis_down[a][side];
      held = held ? push > axis_let_go : push > axis_press;
      if (held && !axis_was_down[a][side])
        device = Device::Gamepad;
    }
  }
}

bool Input::pad_connected() { return pad >= 0; }
bool Input::pad_button_down(unsigned b) { return b < pad_buttons && pad_down[b]; }
bool Input::pad_button_pressed(unsigned b) { return b < pad_buttons && pad_down[b] && !pad_was_down[b]; }
bool Input::pad_button_released(unsigned b) { return b < pad_buttons && !pad_down[b] && pad_was_down[b]; }
float Input::pad_axis(sf::Joystick::Axis a) { return a >= 0 && a < pad_axes ? axis_value[a] : 0.f; }
Input::Device Input::last_device() { return device; }

namespace {
int side_of(const Input::Bind &b) { return b.sign > 0 ? 1 : 0; }
bool valid_axis(int a) { return a >= 0 && a < pad_axes; }
}

bool Input::down(const Bind &b) {
  switch (b.type) {
  case Bind::Type::Key: return key_down(static_cast<sf::Keyboard::Key>(b.code));
  case Bind::Type::Mouse: return mouse_down(static_cast<sf::Mouse::Button>(b.code));
  case Bind::Type::PadButton: return pad_button_down(static_cast<unsigned>(b.code));
  case Bind::Type::PadAxis: return valid_axis(b.code) && axis_down[b.code][side_of(b)];
  default: return false;
  }
}

bool Input::pressed(const Bind &b) {
  switch (b.type) {
  case Bind::Type::Key: return key_pressed(static_cast<sf::Keyboard::Key>(b.code));
  case Bind::Type::Mouse: return mouse_pressed(static_cast<sf::Mouse::Button>(b.code));
  case Bind::Type::PadButton: return pad_button_pressed(static_cast<unsigned>(b.code));
  case Bind::Type::PadAxis:
    return valid_axis(b.code) && axis_down[b.code][side_of(b)] && !axis_was_down[b.code][side_of(b)];
  default: return false;
  }
}

bool Input::released(const Bind &b) {
  switch (b.type) {
  case Bind::Type::Key: return key_released(static_cast<sf::Keyboard::Key>(b.code));
  case Bind::Type::Mouse: return mouse_released(static_cast<sf::Mouse::Button>(b.code));
  case Bind::Type::PadButton: return pad_button_released(static_cast<unsigned>(b.code));
  case Bind::Type::PadAxis:
    return valid_axis(b.code) && !axis_down[b.code][side_of(b)] && axis_was_down[b.code][side_of(b)];
  default: return false;
  }
}

Input::Bind Input::any_pressed(bool want_pad) {
  if (!want_pad) {
    for (int k = 0; k < key_count; ++k)
      if (keys_pressed[k])
        return Bind::key(static_cast<sf::Keyboard::Key>(k));
    for (int b = 0; b < button_count; ++b)
      if (buttons_pressed[b])
        return Bind::mouse(static_cast<sf::Mouse::Button>(b));
    return {};
  }
  for (unsigned b = 0; b < pad_buttons; ++b)
    if (pad_down[b] && !pad_was_down[b])
      return Bind::pad_button(b);
  for (int a = 0; a < pad_axes; ++a)
    for (int side = 0; side < 2; ++side)
      if (axis_down[a][side] && !axis_was_down[a][side])
        return Bind::pad_axis(static_cast<sf::Joystick::Axis>(a), side == 1 ? 1 : -1);
  return {};
}
