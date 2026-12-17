#include "../include/PostService.hpp"
#include "../include/Evaluator.hpp"
#include "../../database/include/db.hpp"

namespace hoot {
    namespace core {

        PostService::PostService(
            sqlite3* db,
            const InstancePolicy& policy
        ) : db_(db), policy_(policy) {}


        PolicyDecision PostService::submitPost(
            const std::string& post_id,
            const std::string& content,
            const std::string& username,
            const Location& location
        ) {

            //evaluate geographic policy
            PolicyDecision decision =
                Evaluator::isLocationAllowed(location, policy_);

            ////Reject if outside
            if (!decision.allowed) {
                return decision;
            }

            
            bool saved = db::save_post(
                db_,
                post_id,
                content,
                policy_.id,
                username
            );

            ///hadle database failure
            if (!saved) {
                decision.allowed = false;
                decision.rejection_reason = "Failed to save post";
            }

            return decision;
        }

    }
}
