#pragma once
#include <SFML/Graphics.hpp>

// Keyboard and mouse state, built from window events by GameSystem each frame.
//
// Use this rather than sf::Keyboard::isKeyPressed. You get a clean pressed and
// released for every actual key press, and it ignores input while the window
// doesn't have focus.
namespace Input {
    // GameSystem calls these, game code doesn't need to.
    void begin_frame();
    void handle_event(const sf::Event &event);
    void poll_gamepad(); // after the events, reads the pad's buttons and axes
    void release_all();  // forget everything that's held (focus lost, window remade)

    bool key_down(sf::Keyboard::Key key);      // held this frame
    bool key_pressed(sf::Keyboard::Key key);   // went down this frame
    bool key_released(sf::Keyboard::Key key);  // went up this frame

    bool mouse_down(sf::Mouse::Button button);
    bool mouse_pressed(sf::Mouse::Button button);
    bool mouse_released(sf::Mouse::Button button);

    // Mouse position in game coordinates (the black bars are taken into account).
    sf::Vector2f mouse_position();

    bool has_focus();

    // --- Gamepad: the first connected controller ---
    bool pad_connected();
    bool pad_button_down(unsigned button);
    bool pad_button_pressed(unsigned button);
    bool pad_button_released(unsigned button);
    // -100..100, or 0 with no pad (or inside the dead zone).
    float pad_axis(sf::Joystick::Axis axis);

    // Which device the player touched last, so prompts and aiming can follow it.
    enum class Device { KeyboardMouse, Gamepad };
    Device last_device();

    // One physical input that an action can be bound to.
    struct Bind {
        enum class Type { None, Key, Mouse, PadButton, PadAxis };
        Type type = Type::None;
        int code = 0; // key, mouse button, pad button or axis
        int sign = 1; // for an axis: which way counts as pressed (+1 / -1)

        static Bind key(sf::Keyboard::Key k) { return {Type::Key, static_cast<int>(k), 1}; }
        static Bind mouse(sf::Mouse::Button b) { return {Type::Mouse, static_cast<int>(b), 1}; }
        static Bind pad_button(unsigned b) { return {Type::PadButton, static_cast<int>(b), 1}; }
        static Bind pad_axis(sf::Joystick::Axis a, int s) { return {Type::PadAxis, static_cast<int>(a), s}; }
        bool is_pad() const { return type == Type::PadButton || type == Type::PadAxis; }
        bool operator==(const Bind &o) const { return type == o.type && code == o.code && (type != Type::PadAxis || sign == o.sign); }
        bool operator!=(const Bind &o) const { return !(*this == o); }
    };
    bool down(const Bind &b);
    bool pressed(const Bind &b);
    bool released(const Bind &b);
    // Whatever got pressed this frame (for remapping): a key or mouse button, or
    // with `pad` a pad button or an axis pushed most of the way. None if nothing.
    Bind any_pressed(bool pad);
}
