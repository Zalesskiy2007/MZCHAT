#include <exception>
#include <iostream>
#include <fstream>

#include "Application.hpp"
#include "PacketTypes.hpp"

mzchat::Session::Session( std::string const& fname )
    : _filename(fname)
{
  load_session();
}

void mzchat::Session::load_session( void )
{
  std::ifstream in_file(_filename);
  if (!in_file.is_open())
    return;
  
  in_file >> _session_id;
  in_file.close();
}

void mzchat::Session::save_session( int64_t s_id )
{
  _session_id = s_id;

  std::ofstream out_file(_filename);
  if (!out_file.is_open())
    return;
  
  out_file << _session_id;
  out_file.close();
}

mzchat::Application::Application( std::string const& ip, asio::ip::port_type port )
    : _ctx{}, _socket{_ctx, asio::ip::udp::endpoint{asio::ip::make_address_v4("127.0.0.1"), 0}},
      _server_endpoint{asio::ip::make_address_v4(ip), port}, _session("session.mzchat")
{
  asio::co_spawn(_ctx, receive_loop(), asio::detached);
}

asio::awaitable<std::size_t> mzchat::Application::async_send_data( void* data, std::size_t size_in_bytes )
{
  auto [err, size] = co_await _socket.async_send_to
  (
    asio::buffer(data, size_in_bytes),
    _server_endpoint,
    asio::as_tuple(asio::use_awaitable)
  );

  if (err)
    throw std::exception{};

  co_return size;
}

asio::awaitable<std::size_t> mzchat::Application::async_send_data( std::string data )
{
  auto [err, size] = co_await _socket.async_send_to
  (
    asio::buffer(data.data(), data.size()),
    _server_endpoint,
    asio::as_tuple(asio::use_awaitable)
  );

  if (err)
    throw std::exception{};

  co_return size;
}

asio::awaitable<std::size_t> mzchat::Application::async_receive_data( void* data, size_t size_in_bytes )
{
  auto [err, size] = co_await _socket.async_receive
  (
    asio::buffer(data, size_in_bytes),
    asio::as_tuple(asio::use_awaitable)
  );

  if (err)
    throw std::exception{};

  co_return size;
}

void mzchat::Application::send_json( nlohmann::json const& data )
{
  asio::co_spawn
  (
    _ctx,
    async_send_data(data.dump()),
    asio::detached
  );
}

void mzchat::Application::send_json_session( nlohmann::json data )
{
  data["session_id"] = _session._session_id;
  send_json(data);
}

asio::awaitable<void> mzchat::Application::receive_loop( void )
{
  std::array<uint8_t, 2048> buffer;

  while (true)
  {
    auto sz = co_await async_receive_data(buffer.data(), buffer.size());
    handle_packet(buffer.data(), sz);
  }
}

void mzchat::Application::handle_packet( uint8_t const* data, std::size_t size_in_bytes )
{
  std::string json_str(reinterpret_cast<char const*>(data), size_in_bytes);
  nlohmann::json resp{};

  try
  {
    resp = nlohmann::json::parse(json_str);
  }
  catch(const std::exception& e)
  {
    return;
  }

  switch (resp["type"].get<mzchat::Packet_Type>())
  {
  case mzchat::Packet_Type::LOGIN_OK:
  {
    int64_t session_id{resp["session_id"].get<int64_t>()};
    _session.save_session(session_id);

    app_status.status_user.user = resp["user"].get<User>();
    auth = true;
  } break;

  case mzchat::Packet_Type::LOGIN_ERROR:
    app_status.status_user.user = User{};
    auth = false;
    break;

  case mzchat::Packet_Type::LOBBY_RESP:
    app_status.status_lobby.chats = resp["chats"].get<std::vector<Chat>>();
    break;

  case mzchat::Packet_Type::CREATE_CHAT_RESP:
    app_status.status_create_chat.users = resp["users"].get<std::vector<User>>();
    break;

  case mzchat::Packet_Type::CHAT_RESP:
    app_status.status_chat.chat = resp["chat"].get<Chat>();
    app_status.status_chat.messages = resp["messages"].get<std::vector<Message>>();
    break;

  case mzchat::Packet_Type::CHAT_UPDATE:
  {
    int64_t chat_id{resp["chat_id"].get<int64_t>()};

    if (chat_id == app_status.status_chat.chat.id)
      app_status.status_chat.messages.push_back(resp["message"].get<Message>());
  } break;

  default:
    break;
  }
}

void mzchat::Application::free_status( void )
{
  app_status.status_lobby.chats.clear();
  app_status.status_lobby.chats.shrink_to_fit();

  app_status.status_create_chat.users.clear();
  app_status.status_create_chat.users.shrink_to_fit();

  app_status.status_chat.messages.clear();
  app_status.status_chat.messages.shrink_to_fit();
  app_status.status_chat.chat = Chat{};
}
