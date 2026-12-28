#include <motor/Window.hpp>

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <stdexcept>
#include <string>

namespace motor
{
namespace
{
std::optional<InputCode> inputCodeFromKey(SDL_Keycode key)
{
    switch (key)
    {
    case SDLK_W: return InputCode::W;
    case SDLK_UP: return InputCode::Up;
    case SDLK_S: return InputCode::S;
    case SDLK_DOWN: return InputCode::Down;
    case SDLK_A: return InputCode::A;
    case SDLK_LEFT: return InputCode::Left;
    case SDLK_D: return InputCode::D;
    case SDLK_RIGHT: return InputCode::Right;
    case SDLK_I: return InputCode::I;
    case SDLK_L: return InputCode::L;
    case SDLK_E: return InputCode::E;
    case SDLK_LSHIFT: return InputCode::LeftShift;
    case SDLK_LCTRL: return InputCode::LeftCtrl;
    case SDLK_ESCAPE: return InputCode::Escape;
    case SDLK_U: return InputCode::U;
    case SDLK_R: return InputCode::R;
    case SDLK_T: return InputCode::T;
    case SDLK_X: return InputCode::X;
    case SDLK_Z: return InputCode::Z;
    case SDLK_PLUS: return InputCode::Plus;
    case SDLK_MINUS: return InputCode::Minus;
    case SDLK_Q: return InputCode::Q;
    case SDLK_P: return InputCode::P;
    case SDLK_O: return InputCode::O;
    case SDLK_K: return InputCode::K;
    case SDLK_C: return InputCode::C;
    case SDLK_F: return InputCode::F;
    case SDLK_V: return InputCode::V;
    case SDLK_F3: return InputCode::F3;
    case SDLK_F4: return InputCode::F4;
    case SDLK_F5: return InputCode::F5;
    case SDLK_1: return InputCode::Num1;
    case SDLK_2: return InputCode::Num2;
    case SDLK_3: return InputCode::Num3;
    case SDLK_7: return InputCode::Num7;
    case SDLK_8: return InputCode::Num8;
    case SDLK_9: return InputCode::Num9;
    case SDLK_DELETE: return InputCode::Delete;
    default: return std::nullopt;
    }
}
} // namespace

Window::Window(const char* title, int width, int height, Graphics graphics)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
    {
        throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (graphics == Graphics::OpenGL)
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        flags |= SDL_WINDOW_OPENGL;
    }
    m_handle = SDL_CreateWindow(title, width, height, flags);
    if (!m_handle)
    {
        std::string error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        throw std::runtime_error("Window creation failed: " + error);
    }
}

Window::~Window()
{
    SDL_DestroyWindow(static_cast<SDL_Window*>(m_handle));
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

DisplaySize Window::currentDisplaySize(int fallbackWidth, int fallbackHeight) const
{
    if (const auto* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay()))
    {
        return {mode->w, mode->h};
    }
    return {fallbackWidth, fallbackHeight};
}

void Window::setIcon(const char* path)
{
    if (SDL_Surface* icon = IMG_Load(path))
    {
        SDL_SetWindowIcon(static_cast<SDL_Window*>(m_handle), icon);
        SDL_DestroySurface(icon);
    }
}

void Window::setPosition(int x, int y)
{
    SDL_SetWindowPosition(static_cast<SDL_Window*>(m_handle), x, y);
}

void Window::setWindowSize(int width, int height)
{
    SDL_SetWindowSize(static_cast<SDL_Window*>(m_handle), width, height);
}

void Window::setFullscreen(bool enabled)
{
    SDL_SetWindowFullscreen(static_cast<SDL_Window*>(m_handle), enabled);
}

bool Window::isFullscreen() const
{
    return (SDL_GetWindowFlags(static_cast<SDL_Window*>(m_handle)) & SDL_WINDOW_FULLSCREEN) != 0;
}

std::optional<InputEvent> Window::pollEvent()
{
    using Type = InputEvent::Type;
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        switch (event.type)
        {
        case SDL_EVENT_QUIT:
            return InputEvent{Type::Quit};
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            if (auto code = inputCodeFromKey(event.key.key))
            {
                return InputEvent{event.key.down ? Type::Press : Type::Release, *code};
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT)
            {
                auto code = event.button.button == SDL_BUTTON_LEFT
                                ? InputCode::MouseLeft : InputCode::MouseRight;
                return InputEvent{event.button.down ? Type::Press : Type::Release,
                                  code, event.button.x, event.button.y};
            }
            break;
        case SDL_EVENT_MOUSE_MOTION:
            return InputEvent{Type::PointerMove, {}, event.motion.x, event.motion.y};
        case SDL_EVENT_MOUSE_WHEEL:
            return InputEvent{Type::Wheel, InputCode::MouseWheel, event.wheel.x,
                              event.wheel.y, event.wheel.integer_y};
        }
    }
    return std::nullopt;
}
} // namespace motor
