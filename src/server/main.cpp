#include <cstdint>
#include <exception>
#include <iostream>

#include "Server.hpp"

int main( void )
{
  try
  {
    mzchat::Server server(9000);
    server.run();
  }
  catch (std::exception const& e)
  {
    std::cerr << "fatal: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
