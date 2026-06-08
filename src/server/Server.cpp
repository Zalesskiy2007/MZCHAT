#include "Server.hpp"
#include "PacketTypes.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <iostream>

#include <asio/as_tuple.hpp>
#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/use_awaitable.hpp>

mzchat::Server::Server( asio::ip::port_type port )
    : _socket{_ctx, asio::ip::udp::endpoint{ asio::ip::make_address_v4("0.0.0.0"), port}}
{
  asio::co_spawn(_ctx, receive_loop(), asio::detached);
}

void mzchat::Server::run( void )
{
  _ctx.run();
}

asio::awaitable<void> mzchat::Server::receive_loop( void )
{
  std::array<uint8_t, 2048> buffer{};

  while (true)
  {
    asio::ip::udp::endpoint endpoint{};

    auto [err, sz] = co_await _socket.async_receive_from
    (
      asio::buffer(buffer),
      endpoint,
      asio::as_tuple(asio::use_awaitable)
    );

    if (err)
    {
      std::cerr << "receive error: " << err.message() << std::endl;
      continue;
    }

    std::string json_str(reinterpret_cast<char const*>(buffer.data()), sz);

    nlohmann::json js;
    try
    {
      js = nlohmann::json::parse(json_str);
    }
    catch (std::exception const& e)
    {
      std::cerr << "bad json" << std::endl;
      continue;
    }

    handle_packet(endpoint, js);
  }
}

asio::awaitable<std::size_t> mzchat::Server::async_send_data( asio::ip::udp::endpoint client_endpoint, std::string data )
{
  auto [_, size] = co_await _socket.async_send_to
  (
    asio::buffer(data.data(), data.size()),
    client_endpoint,
    asio::as_tuple(asio::use_awaitable)
  );

  co_return size;
}

void mzchat::Server::send_json( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js )
{
  asio::co_spawn
  (
    _ctx,
    async_send_data(endpoint, js.dump()),
    asio::detached
  );
}

void mzchat::Server::send_login_error( asio::ip::udp::endpoint const& endpoint, std::string const& reason )
{
  nlohmann::json resp;

  resp["type"] = Packet_Type::LOGIN_ERROR;
  resp["reason"] = reason;

  send_json(endpoint, resp);
}

bool mzchat::Server::is_valid_session( int64_t session_id ) const
{
  return _session_to_user.find(session_id) != _session_to_user.end();
}

void mzchat::Server::handle_packet( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js )
{
  Packet_Type type{js["type"].get<Packet_Type>()};

  if (type == Packet_Type::LOGIN_REQ)
  {
    handle_login(endpoint, js);
    return;
  }

  if (!js.contains("session_id"))
  {
    send_login_error(endpoint, "no_session_id");
    return;
  }

  int64_t session_id{js["session_id"].get<int64_t>()};

  if (!is_valid_session(session_id))
  {
    send_login_error(endpoint, "invalid_session");
    return;
  }

  _session_to_endpoint[session_id] = endpoint;

  switch (type)
  {
    case Packet_Type::LOBBY_REQ:
      handle_lobby(session_id);
      break;
    case Packet_Type::CREATE_CHAT_REQ:
      handle_create_chat_req(session_id);
      break;
    case Packet_Type::CREATE_CHAT_SUBMIT:
      handle_create_chat_submit(session_id, js);
      break;
    case Packet_Type::CHAT_REQ:
      handle_chat_req(session_id, js);
      break;
    case Packet_Type::SEND_MESSAGE_REQ:
      handle_send_message(session_id, js);
      break;
    case Packet_Type::LOGOUT:
      handle_logout(session_id);
      break;
    default:
      break;
  }
}

void mzchat::Server::handle_logout( int64_t session_id )
{
  auto sit{_session_to_user.find(session_id)};
  if (sit == _session_to_user.end())
    return;

  int64_t user_id{sit->second};

  _session_to_user.erase(sit);
  _session_to_endpoint.erase(session_id);

  auto uit{_user_to_sessions.find(user_id)};
  if (uit != _user_to_sessions.end())
  {
    auto& sessions{uit->second};
    sessions.erase(std::remove(sessions.begin(), sessions.end(), session_id), sessions.end());

    if (sessions.empty())
      _user_to_sessions.erase(uit);
  }
}

void mzchat::Server::handle_login( asio::ip::udp::endpoint const& endpoint, nlohmann::json const& js )
{
  if (!js.contains("data"))
  {
    send_login_error(endpoint, "bad_request");
    return;
  }

  auto data{js["data"]};

  std::string username{data.value("username", "")};
  std::string password{data.value("password", "")};

  if (username.empty())
  {
    send_login_error(endpoint, "empty_username");
    return;
  }

  int64_t user_id{};

  auto it{_username_to_id.find(username)};
  if (it == _username_to_id.end())
  {
    user_id = ++_next_user_id;

    UserRecord rec;
    rec.user.id = user_id;
    rec.user.name = username;
    rec.password = password;

    _users.emplace(user_id, rec);
    _username_to_id.emplace(username, user_id);
  }
  else
  {
    user_id = it->second;
    auto& rec{_users.at(user_id)};

    if (rec.password != password)
    {
      send_login_error(endpoint, "wrong_password");
      return;
    }
  }

  int64_t session_id{++_next_session_id};

  _session_to_user[session_id] = user_id;
  _session_to_endpoint[session_id] = endpoint;
  _user_to_sessions[user_id].push_back(session_id);

  nlohmann::json resp;

  resp["type"] = Packet_Type::LOGIN_OK;
  resp["session_id"] = session_id;
  resp["user"] = _users.at(user_id).user;

  send_json(endpoint, resp);
}

void mzchat::Server::handle_lobby( int64_t session_id )
{
  int64_t user_id{_session_to_user.at(session_id)};

  std::vector<Chat> chats;
  for (auto const& pair : _chats)
  {
    auto const& rec{pair.second};
    auto const& p{rec.participants};

    if (std::find(p.begin(), p.end(), user_id) != p.end())
      chats.push_back(rec.chat);
  }

  nlohmann::json resp;

  resp["type"] = Packet_Type::LOBBY_RESP;
  resp["chats"] = chats;

  send_json(_session_to_endpoint.at(session_id), resp);
}

void mzchat::Server::handle_create_chat_req( int64_t session_id )
{
  int64_t self_id{_session_to_user.at(session_id)};

  std::vector<User> users;

  for (auto const& pair : _users)
  {
    if (pair.first == self_id)
      continue;

    users.push_back(pair.second.user);
  }

  nlohmann::json resp;

  resp["type"] = Packet_Type::CREATE_CHAT_RESP;
  resp["users"] = users;

  send_json(_session_to_endpoint.at(session_id), resp);
}

void mzchat::Server::handle_create_chat_submit( int64_t session_id, nlohmann::json const& js )
{
  int64_t self_id{_session_to_user.at(session_id)};

  if (!js.contains("data"))
    return;

  auto data{js["data"]};

  std::string chat_name{data.value("name", "")};
  std::vector<int64_t> user_ids{data.value("user_ids", std::vector<int64_t>{})};

  int64_t chat_id{++_next_chat_id};

  ChatRecord rec;
  rec.chat.id = chat_id;
  rec.chat.name = (chat_name.empty() ? ("chat_" + std::to_string(chat_id)) : chat_name);

  rec.participants.push_back(self_id);

  for (auto u : user_ids)
  {
    if (u == self_id)
      continue;

    if (_users.find(u) == _users.end())
      continue;

    if (std::find(rec.participants.begin(), rec.participants.end(), u) != rec.participants.end())
      continue;

    rec.participants.push_back(u);
  }

  _chats.emplace(chat_id, rec);

  for (auto uid : _chats.at(chat_id).participants)
  {
    auto sit{_user_to_sessions.find(uid)};

    if (sit == _user_to_sessions.end())
      continue;

    for (auto sid : sit->second)
    {
      if (_session_to_endpoint.find(sid) == _session_to_endpoint.end())
        continue;

      handle_lobby(sid);
    }
  }
}

void mzchat::Server::handle_chat_req( int64_t session_id, nlohmann::json const& js )
{
  int64_t user_id{_session_to_user.at(session_id)};

  if (!js.contains("chat_id"))
    return;

  int64_t chat_id{js["chat_id"].get<int64_t>()};

  auto cit{_chats.find(chat_id)};
  if (cit == _chats.end())
    return;

  auto const& rec{cit->second};
  auto const& p{rec.participants};
  if (std::find(p.begin(), p.end(), user_id) == p.end())
    return;

  nlohmann::json resp;

  resp["type"] = Packet_Type::CHAT_RESP;
  resp["chat"] = rec.chat;
  resp["messages"] = rec.messages;

  send_json(_session_to_endpoint.at(session_id), resp);
}

void mzchat::Server::handle_send_message( int64_t session_id, nlohmann::json const& js )
{
  int64_t user_id = _session_to_user.at(session_id);

  if (!js.contains("data"))
    return;

  auto data{js["data"]};

  int64_t chat_id{data.value("chat_id", int64_t{-1})};
  std::string text{data.value("text", "")};

  if (text.empty())
    return;

  auto cit{_chats.find(chat_id)};
  if (cit == _chats.end())
    return;

  auto& rec{cit->second};
  auto& p{rec.participants};

  if (std::find(p.begin(), p.end(), user_id) == p.end())
    return;

  Message msg;
  msg.id = ++_next_message_id;
  msg.author = _users.at(user_id).user;
  msg.text = std::move(text);

  rec.messages.push_back(msg);

  push_chat_update(chat_id, rec.messages.back());
}

void mzchat::Server::push_chat_update( int64_t chat_id, Message const& message )
{
  auto cit{_chats.find(chat_id)};
  if (cit == _chats.end())
    return;

  nlohmann::json upd;

  upd["type"] = Packet_Type::CHAT_UPDATE;
  upd["chat_id"] = chat_id;
  upd["message"] = message;

  for (auto uid : cit->second.participants)
  {
    auto sit{_user_to_sessions.find(uid)};

    if (sit == _user_to_sessions.end())
      continue;

    for (auto sid : sit->second)
    {
      auto eit{_session_to_endpoint.find(sid)};

      if (eit == _session_to_endpoint.end())
        continue;

      send_json(eit->second, upd);
    }
  }
}
