#include <asio.hpp>
#include <iostream>
#include <string>

#include "ui/Window.hpp"

int main( void )
{ 
  mzchat::Window& win{mzchat::Window::GetRef()};
  mzchat::Application app{"127.0.0.1", 9000};
  mzchat::UI_Handler ui{win.width(), win.height(), app};

  win.run(ui, app);

  return 0;
}
