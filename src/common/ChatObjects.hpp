#ifndef __ChatObjects_hpp_
#define __ChatObjects_hpp_

#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace mzchat
{
  struct User
  {
    std::string name{"Miguel"};
    int64_t id{};

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(User, name, id)
  };

  struct Message
  {
    User author{};
    std::string text{};
    int64_t id{};

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Message, author, text, id)
  };

  struct Chat
  {
    int64_t id{};
    std::string name{};

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Chat, id, name)
  };
}

#endif
