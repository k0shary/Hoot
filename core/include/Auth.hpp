#pragma once

#include <string>

namespace hoot {
  namespace auth {

    //authentication
    bool hash_password(const std::string& password, std::string& password_hash);
    bool verify_password(const std::string& password, const std::string& password_hash);

    //sessions
    std::string generate_session_token();
    std::string hash_session_token(const std::string& token);

  }
}
