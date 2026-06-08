#ifndef MZCHAT_SERVER_HPP
#define MZCHAT_SERVER_HPP

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <asio.hpp>
#include <asio/awaitable.hpp>

#include <nlohmann/json.hpp>

#include "ChatObjects.hpp"

namespace mzchat
{
  struct UserRecord
  {
    User user{};
    std::string password{};
  };

  struct ChatRecord
  {
    Chat chat{};
    std::vector<int64_t> participants{};
    std::vector<Message> messages{};
  };

  class Server
  {
  public:
    Server( void ) = delete;
    explicit Server( asio::ip::port_type port );

    void run( void );

  private:
    asio::awaitable<void> receive_loop( void );

    asio::awaitable<std::size_t> async_send_data( asio::ip::udp::endpoint client_endpoint, std::string data );
    void send_json( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js );
    void send_login_error( asio::ip::udp::endpoint const& endpoint, std::string const& reason );

    void handle_packet( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js );

    void handle_logout( int64_t session_id );
    void handle_login( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js );
    void handle_lobby( int64_t session_id );
    void handle_create_chat_req( int64_t session_id );
    void handle_create_chat_submit( int64_t session_id, nlohmann::json const& js );
    void handle_chat_req( int64_t session_id, nlohmann::json const& js );
    void handle_send_message( int64_t session_id, nlohmann::json const& js );

    void push_chat_update( int64_t chat_id, Message const& message );

    bool is_valid_session( int64_t session_id ) const;

    asio::io_context _ctx{};
    asio::ip::udp::socket _socket;

    std::unordered_map<int64_t, UserRecord> _users{};
    std::unordered_map<std::string, int64_t> _username_to_id{};
    std::unordered_map<int64_t, ChatRecord> _chats{};

    std::unordered_map<int64_t, int64_t> _session_to_user{};
    std::unordered_map<int64_t, asio::ip::udp::endpoint> _session_to_endpoint{};
    std::unordered_map<int64_t, std::vector<int64_t>> _user_to_sessions{};

    int64_t _next_user_id{0};
    int64_t _next_chat_id{0};
    int64_t _next_message_id{0};
    int64_t _next_session_id{0};
  };
}

#endif
