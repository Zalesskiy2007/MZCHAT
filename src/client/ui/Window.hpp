#ifndef __Window_hpp_
#define __Window_hpp_

#include <cstdint>
#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

#include "UI_Handler.hpp"
#include "Application.hpp"

namespace mzchat
{
  class Window
  {
  private:
    int _width{};
    int _height{};
    std::string _name{};
    SDL_GLContext _gl_context{};
    SDL_Window* _window{};

    Window( int width, int height, std::string const& name );
  public:
    Window( void ) = delete;
    
    static Window& GetRef( void );

    void run( UI_Handler& ui_handler, Application& app );

    int width( void ) { return _width; };
    int height( void ) { return _height; };

    ~Window( void );
  };
}

#endif
