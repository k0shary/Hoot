#pragma once

#include "types.hpp"
#include <sqlite3.h>
#include <string>

namespace hoot {
    namespace core {

        class PostService {
        private:
            sqlite3* db_;
            InstancePolicy policy_;

        public:
            PostService(sqlite3* db, const InstancePolicy& policy);

            PolicyDecision submitPost(
                const std::string& post_id,
                const std::string& content,
                const std::string& username,
                const Location& location
            );
        };

    }
}
