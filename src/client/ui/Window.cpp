#include <exception>

#include "Window.hpp"

#include <imgui.h>
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

mzchat::Window::Window( int width, int height, std::string const& name )
    : _width(width), _height(height), _name(name)
{
  if (!SDL_Init(SDL_INIT_VIDEO))
    throw std::exception{};

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

  _window = SDL_CreateWindow
  (
    _name.c_str(),
    _width,
    _height,
    SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
  );

  if (_window == nullptr)
    throw std::exception{};
  
  _gl_context = SDL_GL_CreateContext(_window);
  
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();

  ImGui::StyleColorsDark();

  ImGui_ImplSDL3_InitForOpenGL(_window, _gl_context);
  ImGui_ImplOpenGL3_Init("#version 330");
}

mzchat::Window::~Window( void )
{
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplSDL3_Shutdown();

  ImGui::DestroyContext();

  SDL_GL_DestroyContext(_gl_context);
  SDL_DestroyWindow(_window);

  SDL_Quit();
}

mzchat::Window& mzchat::Window::GetRef( void )
{
  static Window inner(700, 700, "MZCHAT");

  return inner;
}

void mzchat::Window::run( UI_Handler& ui_handler, Application& app )
{
  bool running = true;

  while (running)
  {
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
      ImGui_ImplSDL3_ProcessEvent(&event);

      if (event.type == SDL_EVENT_QUIT)
        running = false;
      if (event.type == SDL_EVENT_WINDOW_RESIZED)
      {
        _width  = event.window.data1;
        _height = event.window.data2;

        ui_handler.set_width(_width);
        ui_handler.set_height(_height);

        glViewport(0, 0, _width, _height);
      }
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    ImGuiViewport const* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize   |
      ImGuiWindowFlags_NoMove     |
      ImGuiWindowFlags_NoCollapse;

    app.poll();
 
    // start draw
    ui_handler.draw(flags, app);
    // end draw

    ImGui::Render();

    glViewport(0, 0, _width, _height);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    SDL_GL_SwapWindow(_window);
  }
}
