#ifndef __UI_Handler_hpp_
#define __UI_Handler_hpp_

#include <imgui.h>
#include <cstdint>
#include <string>
#include <vector>

#include "Application.hpp"

namespace mzchat
{
  class UI_Handler
  {
  private:
    class Navigator
    {
    public:
      enum class UI_Pages
      {
        LOGIN,
        LOBBY,
        CREATE_CHAT,
        CHAT,
      };

      void navigate( UI_Pages const& new_status );
      UI_Pages get_status( void );
    private:
      UI_Pages _status{UI_Pages::LOGIN};
    } _cursor;
  
    int _width{};
    int _height{};

    void draw_login( ImGuiWindowFlags flags, Application& app );
    void draw_lobby( ImGuiWindowFlags flags, Application& app );
    void draw_create_chat( ImGuiWindowFlags flags, Application& app );
    void draw_chat( ImGuiWindowFlags flags, Application& app );

    void request_data_lobby( Application& app ) const;
    void request_data_create_chat( Application& app ) const;
    void request_data_chat( Application& app, int64_t chat_id ) const;
    void request_login( Application& app, std::string const& username, std::string const& password ) const;
    void request_logout( Application& app );

    void submit_create_chat( Application& app, std::string const& name, std::vector<int64_t> const& user_ids ) const;
    void send_message( Application& app, int64_t chat_id, std::string const& text ) const;

  public:
    UI_Handler( void ) = delete;
    UI_Handler( int width, int height, Application& app );

    void set_width( int val ) { _width = val; }
    void set_height( int val ) { _height = val; }

    void draw( ImGuiWindowFlags flags, Application& app );
  };
}

#endif
