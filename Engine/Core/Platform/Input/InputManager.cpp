#include "Core/Platform/Input/InputManager.hpp"
#include "Core/Platform/Platform.hpp"

namespace
{
    // Maps an engine Key to the matching SDL scancode.
    constexpr SDL_Scancode ToScancode(Key key) noexcept
    {
        switch (key)
        {
        case Key::A: return SDL_SCANCODE_A;
        case Key::B: return SDL_SCANCODE_B;
        case Key::C: return SDL_SCANCODE_C;
        case Key::D: return SDL_SCANCODE_D;
        case Key::E: return SDL_SCANCODE_E;
        case Key::F: return SDL_SCANCODE_F;
        case Key::G: return SDL_SCANCODE_G;
        case Key::H: return SDL_SCANCODE_H;
        case Key::I: return SDL_SCANCODE_I;
        case Key::J: return SDL_SCANCODE_J;
        case Key::K: return SDL_SCANCODE_K;
        case Key::L: return SDL_SCANCODE_L;
        case Key::M: return SDL_SCANCODE_M;
        case Key::N: return SDL_SCANCODE_N;
        case Key::O: return SDL_SCANCODE_O;
        case Key::P: return SDL_SCANCODE_P;
        case Key::Q: return SDL_SCANCODE_Q;
        case Key::R: return SDL_SCANCODE_R;
        case Key::S: return SDL_SCANCODE_S;
        case Key::T: return SDL_SCANCODE_T;
        case Key::U: return SDL_SCANCODE_U;
        case Key::V: return SDL_SCANCODE_V;
        case Key::W: return SDL_SCANCODE_W;
        case Key::X: return SDL_SCANCODE_X;
        case Key::Y: return SDL_SCANCODE_Y;
        case Key::Z: return SDL_SCANCODE_Z;
        case Key::Up:    return SDL_SCANCODE_UP;
        case Key::Down:  return SDL_SCANCODE_DOWN;
        case Key::Left:  return SDL_SCANCODE_LEFT;
        case Key::Right: return SDL_SCANCODE_RIGHT;
        case Key::Num0: return SDL_SCANCODE_0;
        case Key::Num1: return SDL_SCANCODE_1;
        case Key::Num2: return SDL_SCANCODE_2;
        case Key::Num3: return SDL_SCANCODE_3;
        case Key::Num4: return SDL_SCANCODE_4;
        case Key::Num5: return SDL_SCANCODE_5;
        case Key::Num6: return SDL_SCANCODE_6;
        case Key::Num7: return SDL_SCANCODE_7;
        case Key::Num8: return SDL_SCANCODE_8;
        case Key::Num9: return SDL_SCANCODE_9;
        case Key::Escape:       return SDL_SCANCODE_ESCAPE;
        case Key::Enter:        return SDL_SCANCODE_RETURN;
        case Key::Backspace:    return SDL_SCANCODE_BACKSPACE;
        case Key::LeftControl:  return SDL_SCANCODE_LCTRL;
        case Key::RightControl: return SDL_SCANCODE_RCTRL;
        case Key::LeftShift:    return SDL_SCANCODE_LSHIFT;
        case Key::RightShift:   return SDL_SCANCODE_RSHIFT;
        // The mouse wheel has no scancode: IsKeyDown and IsKeyPressed handle it before this is called.
        case Key::ScrollUp:
        case Key::ScrollDown:   return SDL_SCANCODE_UNKNOWN;
        default: return SDL_SCANCODE_UNKNOWN;
        }
    }
}

InputManager& InputManager::Instance() noexcept
{
    static InputManager instance; // created on first call, destroyed when the program exits
    return instance;
}

bool InputManager::IsKeyDown(Key key) const noexcept
{
    // The wheel is not part of SDL's keyboard state: it only arrives as events, collected in m_scrollDelta.
    if (key == Key::ScrollUp)
    {
        return IsScrollUp();
    }
    if (key == Key::ScrollDown)
    {
        return IsScrollDown();
    }

    Uint8 const* keys = SDL_GetKeyboardState(nullptr);
    return keys[ToScancode(key)] != 0;
}

bool InputManager::IsKeyUp(Key key) const noexcept
{
    // The wheel is not part of SDL's keyboard state: it only arrives as events, collected in m_scrollDelta.
    if (key == Key::ScrollUp)
    {
        return IsScrollUp();
    }
    if (key == Key::ScrollDown)
    {
        return IsScrollDown();
    }

    Uint8 const* keys = SDL_GetKeyboardState(nullptr);
    return keys[ToScancode(key)] == 0;
}

bool InputManager::IsKeyPressed(Key key) const noexcept
{
    // A wheel can't be held, so every frame it moves counts as a press.
    if (key == Key::ScrollUp || key == Key::ScrollDown)
    {
        return IsKeyDown(key);
    }

    bool const is_down = IsKeyDown(key);
    bool const was_down = m_previousState[static_cast<std::size_t>(key)];
    return is_down && !was_down;
}

bool InputManager::IsScrollUp() const noexcept
{
    return m_scrollDelta > 0.0f;
}

bool InputManager::IsScrollDown() const noexcept
{
    return m_scrollDelta < 0.0f;
}

void InputManager::EndFrame() noexcept
{
    Uint8 const* keys = SDL_GetKeyboardState(nullptr);
    for (std::size_t i = 0; i < KeyCount; ++i)
    {
        m_previousState[i] = keys[ToScancode(static_cast<Key>(i))] != 0;
    }

    m_scrollDelta = 0.0f; // the next frame starts with the wheel still
}

void InputManager::AddScroll(float notches) noexcept
{
    m_scrollDelta += notches; // several wheel events can arrive in one frame
}