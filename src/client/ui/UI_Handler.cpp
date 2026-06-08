#include <cstdlib>
#include <cstdint>

#include <nlohmann/json.hpp>

#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include "UI_Handler.hpp"
#include "PacketTypes.hpp"

mzchat::UI_Handler::UI_Handler( int width, int height, Application& app )
    : _width(width), _height(height) {}

void mzchat::UI_Handler::draw_login( ImGuiWindowFlags flags, Application& app )
{
  ImGui::Begin("Login", nullptr, flags);
  
  static char username_buffer[256]{};
  ImGui::SetCursorPos(ImVec2((double)_width / 4, (double)_height / 4));
  ImGui::SetNextItemWidth((double)_width / 2);
  ImGui::InputTextWithHint("##username", "username", username_buffer, sizeof(username_buffer));

  static char password_buffer[256]{};
  ImGui::SetCursorPos(ImVec2((double)_width / 4, (double)_height / 3));
  ImGui::SetNextItemWidth((double)_width / 2);
  ImGui::InputTextWithHint("##password", "password", password_buffer, sizeof(password_buffer));

  ImGui::SetCursorPos(ImVec2((double)_width / 4, (double)_height / 2));
  if (ImGui::Button("Login", ImVec2((double)_width / 2, (double)_height / 8)))
  {
    request_login(app, username_buffer, password_buffer);

    memset(username_buffer, 0, sizeof(username_buffer));
    memset(password_buffer, 0, sizeof(password_buffer));
  }

  ImGui::End();
}

void mzchat::UI_Handler::draw_lobby( ImGuiWindowFlags flags, Application& app )
{
  ImGui::Begin("Lobby", nullptr, flags);

  char const* username{app.app_status.status_user.user.name.c_str()};

  ImGui::SetCursorPos(ImVec2((double)_width / 2 - (double)ImGui::CalcTextSize(username).x / 2, 10.0));
  ImGui::SetWindowFontScale(1.5);
  ImGui::TextColored(ImVec4(0, 0.9, 0.5, 1), "%s", username);
  ImGui::SetWindowFontScale(1.0);

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::SetCursorPosX(40);
  if (ImGui::Button("Create new chat", ImVec2((double)_width / 4, 40)))
  {
    _cursor.navigate(Navigator::UI_Pages::CREATE_CHAT);
    request_data_create_chat(app);
  }
  ImGui::SameLine();
  ImGui::SetCursorPosX(_width - (double)_width / 4 - 40);
  if (ImGui::Button("Logout", ImVec2((double)_width / 4, 40)))
  {
    _cursor.navigate(Navigator::UI_Pages::LOGIN);
    request_logout(app);
  }

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::Text("Chats:");

  ImGui::BeginChild
  (
    "chat_list",
    ImVec2(0, ImGui::GetContentRegionAvail().y),
    true,
    ImGuiWindowFlags_AlwaysVerticalScrollbar
  );

  auto& chats{app.app_status.status_lobby.chats};

  for (auto& chat : chats)
  {
    std::string button_label{chat.name + "##" + std::to_string(chat.id)};

    if (ImGui::Button(button_label.c_str(), ImVec2(-1, 40)))
    {
      _cursor.navigate(Navigator::UI_Pages::CHAT);
      request_data_chat(app, chat.id);
    }
  }

  ImGui::EndChild();

  ImGui::End();
}

void mzchat::UI_Handler::draw_create_chat( ImGuiWindowFlags flags, Application& app )
{
  ImGui::Begin("Create chat", nullptr, flags);

  static char chat_name_buffer[256]{};
  static std::vector<bool> selected{};

  auto& users{app.app_status.status_create_chat.users};

  if (selected.size() != users.size())
    selected.assign(users.size(), false);

  std::string title{"Create new chat"};
  ImGui::SetCursorPos(ImVec2((double)_width / 2 - (double)ImGui::CalcTextSize(title.c_str()).x / 2, 10.0));
  ImGui::SetWindowFontScale(1.5);
  ImGui::TextColored(ImVec4(0, 0.9, 0.5, 1), "%s", title.c_str());
  ImGui::SetWindowFontScale(1.0);

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::SetCursorPosX((double)_width / 4);
  ImGui::SetNextItemWidth((double)_width / 2);
  ImGui::InputTextWithHint("##chat_name", "Chat name", chat_name_buffer, sizeof(chat_name_buffer));

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::Text("Add users:");

  ImGui::BeginChild
  (
    "users_list",
    ImVec2(0, ImGui::GetContentRegionAvail().y - 90),
    true,
    ImGuiWindowFlags_AlwaysVerticalScrollbar
  );

  for (size_t i{0}; i < users.size(); ++i)
  {
    bool b{selected[i]};

    std::string label{users[i].name + "##user_" + std::to_string(users[i].id)};
    if (ImGui::Checkbox(label.c_str(), &b))
      selected[i] = b;
  }

  ImGui::EndChild();

  ImGui::Spacing();

  ImGui::SetCursorPosX((double)_width / 4);
  if (ImGui::Button("Create", ImVec2((double)_width / 2, 30)))
  {
    std::vector<int64_t> ids;

    for (size_t i{0}; i < users.size(); ++i)
      if (selected[i])
        ids.push_back(users[i].id);

    submit_create_chat(app, chat_name_buffer, ids);

    memset(chat_name_buffer, 0, sizeof(chat_name_buffer));
    selected.clear();

    _cursor.navigate(Navigator::UI_Pages::LOBBY);
    request_data_lobby(app);
  }

  ImGui::SetCursorPosX((double)_width / 4);
  if (ImGui::Button("Back", ImVec2((double)_width / 2, 30)))
  {
    memset(chat_name_buffer, 0, sizeof(chat_name_buffer));
    selected.clear();

    _cursor.navigate(Navigator::UI_Pages::LOBBY);
    request_data_lobby(app);
  }

  ImGui::End();
}

void mzchat::UI_Handler::draw_chat( ImGuiWindowFlags flags, Application& app )
{
  ImGui::Begin("Chat", nullptr, flags);

  auto& chat{app.app_status.status_chat.chat};
  auto& messages{app.app_status.status_chat.messages};
  int64_t self_id{app.app_status.status_user.user.id};

  ImGui::SetCursorPos(ImVec2((double)_width / 2 - (double)ImGui::CalcTextSize(chat.name.c_str()).x / 2, 10.0));
  ImGui::SetWindowFontScale(1.5);
  ImGui::TextColored(ImVec4(0, 0.9, 0.5, 1), "%s", chat.name.c_str());
  ImGui::SetWindowFontScale(1.0);

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::SetCursorPosX((double)_width / 4);
  if (ImGui::Button("Back", ImVec2((double)_width / 2, 30)))
  {
    _cursor.navigate(Navigator::UI_Pages::LOBBY);
    request_data_lobby(app);

    ImGui::End();
    return;
  }

  ImGui::Spacing();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::BeginChild
  (
    "messages_list",
    ImVec2(0, ImGui::GetContentRegionAvail().y - 50),
    true,
    ImGuiWindowFlags_AlwaysVerticalScrollbar
  );

  for (auto& msg : messages)
  {
    bool is_self{msg.author.id == self_id};
    ImVec4 color{is_self ? ImVec4(0.5, 1.0, 0.7, 1.0) : ImVec4(0.6, 0.6, 1.0, 1.0)};

    ImGui::TextColored(color, "%s:", msg.author.name.c_str());
    ImGui::Indent();
    ImGui::TextWrapped("%s", msg.text.c_str());
    ImGui::Unindent();
    ImGui::Spacing();
  }

  if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f)
    ImGui::SetScrollHereY(1.0f);

  ImGui::EndChild();

  static char msg_buffer[2048]{};
  ImGui::SetNextItemWidth((double)_width * 0.75);
  bool enter_pressed = ImGui::InputTextWithHint
  (
    "##message",
    "Type a message...",
    msg_buffer,
    sizeof(msg_buffer),
    ImGuiInputTextFlags_EnterReturnsTrue
  );
  ImGui::SameLine();

  if ((enter_pressed || ImGui::Button("Send")) && msg_buffer[0] != '\0')
  {
    send_message(app, chat.id, msg_buffer);
    memset(msg_buffer, 0, sizeof(msg_buffer));
  }

  ImGui::End();
}

void mzchat::UI_Handler::Navigator::navigate( UI_Pages const& new_status )
{
  _status = new_status;
}

mzchat::UI_Handler::Navigator::UI_Pages mzchat::UI_Handler::Navigator::get_status( void )
{
  return _status;
}

void mzchat::UI_Handler::draw( ImGuiWindowFlags flags, Application& app )
{
  if (!app.auth)
  {
    app.free_status();
    _cursor.navigate(Navigator::UI_Pages::LOGIN);
  }
  else if (_cursor.get_status() == Navigator::UI_Pages::LOGIN)
  {
    request_data_lobby(app);
    _cursor.navigate(Navigator::UI_Pages::LOBBY);
  }

  switch (_cursor.get_status())
  {
  case Navigator::UI_Pages::LOGIN:
    draw_login(flags, app);
    break;
  case Navigator::UI_Pages::LOBBY:
    draw_lobby(flags, app);
    break;
  case Navigator::UI_Pages::CREATE_CHAT:
    draw_create_chat(flags, app);
    break;
  case Navigator::UI_Pages::CHAT:
    draw_chat(flags, app);
    break;

  default:
    break;
  }
}

void mzchat::UI_Handler::request_data_lobby( Application& app ) const
{
  nlohmann::json js;

  js["type"] = Packet_Type::LOBBY_REQ;

  app.free_status();
  app.send_json_session(js);
}

void mzchat::UI_Handler::request_data_create_chat( Application& app ) const
{
  nlohmann::json js;
  js["type"] = Packet_Type::CREATE_CHAT_REQ;

  app.free_status();
  app.send_json_session(js);
}

void mzchat::UI_Handler::request_data_chat( Application& app, int64_t chat_id ) const
{
  nlohmann::json req;
  req["type"] = Packet_Type::CHAT_REQ;
  req["chat_id"] = chat_id;

  app.free_status();
  app.send_json_session(req);
}

void mzchat::UI_Handler::request_login( Application& app, std::string const& username, std::string const& password ) const
{
  nlohmann::json js;
  js["type"] = Packet_Type::LOGIN_REQ;
  js["data"] =
  {
    {"username", username},
    {"password", password}
  };

  app.free_status();
  app.send_json(js);
}

void mzchat::UI_Handler::submit_create_chat( Application& app, std::string const& name, std::vector<int64_t> const& user_ids ) const
{
  nlohmann::json js;

  js["type"] = Packet_Type::CREATE_CHAT_SUBMIT;
  js["data"] =
  {
    {"name", name},
    {"user_ids", user_ids}
  };

  app.send_json_session(js);
}

void mzchat::UI_Handler::send_message( Application& app, int64_t chat_id, std::string const& text ) const
{
  nlohmann::json js;

  js["type"] = Packet_Type::SEND_MESSAGE_REQ;
  js["data"] =
  {
    {"chat_id", chat_id},
    {"text", text}
  };

  app.send_json_session(js);
}

void mzchat::UI_Handler::request_logout( Application& app )
{
  nlohmann::json js;
  
  js["type"] = Packet_Type::LOGOUT;

  app.free_status();
  app.send_json_session(js);
}
