#include "../include/Auth.hpp"
#include <sodium.h>

namespace hoot {
  namespace auth {

    bool hash_password(const std::string& password, std::string& password_hash) {

      if (password.empty() || sodium_init() < 0) return false;

      char hash[crypto_pwhash_STRBYTES];

      if (crypto_pwhash_str(
            hash,
            password.c_str(),
            password.size(),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
          ) != 0) {
        return false;
      }

      password_hash = hash;
      return true;
    }

    ////checks password against stored hash
    bool verify_password(const std::string& password, const std::string& password_hash) {

      if (password.empty() || password_hash.empty() || sodium_init() < 0) return false;

      return crypto_pwhash_str_verify(
          password_hash.c_str(),
          password.c_str(),
          password.size()
      ) == 0;
    }

    std::string generate_session_token() {

      if (sodium_init() < 0) return "";

      unsigned char token[32];
      randombytes_buf(token, sizeof(token));

      char token_hex[sizeof(token) * 2 + 1];

      sodium_bin2hex(
          token_hex,
          sizeof(token_hex),
          token,
          sizeof(token)
      );

      return std::string(token_hex);
    }

    std::string hash_session_token(const std::string& token) {

      if (token.empty() || sodium_init() < 0) return "";

      unsigned char hash[32];

      if (crypto_generichash(
            hash,
            sizeof(hash),
            reinterpret_cast<const unsigned char*>(token.data()),
            token.size(),
            nullptr,
            0
          ) != 0) {
        return "";
      }

      char hash_hex[sizeof(hash) * 2 + 1];

      sodium_bin2hex(
          hash_hex,
          sizeof(hash_hex),
          hash,
          sizeof(hash)
      );

      return std::string(hash_hex);
    }

  }
}
