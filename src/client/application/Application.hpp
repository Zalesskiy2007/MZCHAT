#ifndef __Application_hpp_
#define __Application_hpp_

#include <string>
#include <vector>
#include <cstdint>

#include <asio.hpp>
#include <asio/as_tuple.hpp>
#include <asio/buffer.hpp>
#include <asio/detached.hpp>
#include <asio/steady_timer.hpp>
#include <asio/this_coro.hpp>
#include <asio/use_awaitable.hpp>

#include <nlohmann/json.hpp>

#include "ChatObjects.hpp"

namespace mzchat
{
  struct StatusUser
  {
    User user{};
  };
  
  struct StatusLobby
  {
    std::vector<Chat> chats{};
  };

  struct StatusCreateChat
  {
    std::vector<User> users{};
  };

  struct StatusChat
  {
    std::vector<Message> messages{};
    Chat chat{};
  };
  
  class Session
  {
  private:
    friend class Application;

    int64_t _session_id{};
    std::string _filename{};
  public:
    Session( std::string const& fname );
    void load_session( void );
    void save_session( int64_t s_id );
  };

  class Application
  {
  private:
    asio::io_context _ctx{};
    asio::ip::udp::socket _socket;
    asio::ip::udp::endpoint _server_endpoint;

    Session _session;

    void handle_packet( uint8_t const* data, std::size_t size_in_bytes );
    asio::awaitable<void> receive_loop( void );
  public:
    struct AppStatus
    {
      StatusUser status_user{};
      StatusChat status_chat{};
      StatusCreateChat status_create_chat{};
      StatusLobby status_lobby{};
    } app_status; 
    bool auth{true};

    Application( void ) = delete;
    Application( std::string const& ip, asio::ip::port_type port );

    void poll( void ) { _ctx.poll(); };

    void free_status( void );

    asio::awaitable<std::size_t> async_send_data( void* data, size_t size_in_bytes );
    asio::awaitable<std::size_t> async_send_data( std::string data );

    asio::awaitable<std::size_t> async_receive_data( void* data, size_t size_in_bytes );

    void send_json( nlohmann::json const& data );
    void send_json_session( nlohmann::json data );
  };
}

#endif
