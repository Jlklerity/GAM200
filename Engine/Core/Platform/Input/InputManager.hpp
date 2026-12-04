/**
 * @file  InputManager.hpp
 * @author Jeremy Lim
 * @brief Keyboard and mouse wheel state: keys held down and keys pressed this frame.
 */
#pragma once

#include <array>
#include <cstddef>

enum class Key
{
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Up, Down, Left, Right,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Escape, Enter, Backspace,
    LeftControl, RightControl,
    LeftShift, RightShift,
    ScrollUp, ScrollDown,
    Count
};

class Application;
namespace Window
{
    void PollEvents() noexcept;
}

// The one input manager for the whole game. Get it with InputManager::Instance().
class InputManager
{
public:
    // Returns the single shared InputManager, created on first use.
    static InputManager& Instance() noexcept;

    // Singleton: no copies.
    InputManager(InputManager const&) = delete;
    InputManager& operator=(InputManager const&) = delete;

    // True while the key is held down. For ScrollUp / ScrollDown: the wheel moved that way this frame.
    bool IsKeyDown(Key key) const noexcept;
    // True only on the frame the key goes down. For ScrollUp / ScrollDown: the same as IsKeyDown.
    bool IsKeyPressed(Key key) const noexcept;
    // True on any frame the mouse wheel moved up (away from you). Same as IsKeyDown(Key::ScrollUp).
    bool IsScrollUp() const noexcept;
    // True on any frame the mouse wheel moved down (towards you). Same as IsKeyDown(Key::ScrollDown).
    bool IsScrollDown() const noexcept;

    bool IsKeyUp(Key key) const noexcept;

private:
    friend class Application;                  // only the engine's main loop may call EndFrame
    friend void Window::PollEvents() noexcept; // only the window passes on mouse wheel events

    InputManager() = default;

    // Remembers this frame's key states. Called once at the end of every frame so IsKeyPressed works.
    void EndFrame() noexcept;
    // Adds a mouse wheel movement the OS reported this frame, in notches (positive = up).
    void AddScroll(float notches) noexcept;

    static constexpr std::size_t KeyCount = static_cast<std::size_t>(Key::Count);
    std::array<bool, KeyCount> m_previousState{};
    float                      m_scrollDelta = 0.0f; // wheel movement this frame; EndFrame resets it
};
