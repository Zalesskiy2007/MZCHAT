#ifndef __PacketTypes_hpp_
#define __PacketTypes_hpp_

#include <nlohmann/json.hpp>

namespace mzchat
{
  enum class Packet_Type
  {
    LOGIN_REQ,
    LOGIN_OK,
    LOGIN_ERROR,

    LOBBY_REQ,
    LOBBY_RESP,

    CREATE_CHAT_REQ,
    CREATE_CHAT_RESP,
    CREATE_CHAT_SUBMIT,

    CHAT_REQ,
    CHAT_RESP,

    SEND_MESSAGE_REQ,
    CHAT_UPDATE,

    LOGOUT,
  };

  NLOHMANN_JSON_SERIALIZE_ENUM
  (
    Packet_Type,
    {
      {Packet_Type::LOGIN_REQ, "login_req"},
      {Packet_Type::LOGIN_OK, "login_ok"},
      {Packet_Type::LOGIN_ERROR, "login_error"},

      {Packet_Type::LOBBY_REQ, "lobby_req"},
      {Packet_Type::LOBBY_RESP, "lobby_resp"},

      {Packet_Type::CREATE_CHAT_REQ, "create_chat_req"},
      {Packet_Type::CREATE_CHAT_RESP, "create_chat_resp"},
      {Packet_Type::CREATE_CHAT_SUBMIT, "create_chat_submit"},

      {Packet_Type::CHAT_REQ, "chat_req"},
      {Packet_Type::CHAT_RESP, "chat_resp"},

      {Packet_Type::SEND_MESSAGE_REQ, "send_message_req"},
      {Packet_Type::CHAT_UPDATE, "chat_update"},
      {Packet_Type::LOGOUT, "logout"},
    }
  );
}

#endif
