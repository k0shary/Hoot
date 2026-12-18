#include "../include/server.hpp"
#include "../include/httplib.h"
#include "../../core/include/PostService.hpp"
#include "../../database/include/db.hpp"
#include "../../core/include/Evaluator.hpp"
#include "nlohmann/json.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "../../core/include/Auth.hpp"
#include <chrono>
#include <cctype>

using json = nlohmann::json;
static hoot::network::server* g_server_instance = nullptr;
//escape user generated text before inserting it into HTML
std::string escape_html(const std::string& input) {
    std::string output;

    for (char c : input) {
        switch (c) {
            case '&':  output += "&amp;";  break;
            case '<':  output += "&lt;";   break;
            case '>':  output += "&gt;";   break;
            case '"':  output += "&quot;"; break;
            case '\'': output += "&#39;";  break;
            default:   output += c;       break;
        }
    }

    return output;
}

// std::string read_ui(const std::string& path){
//     std::ifstream f(path);
//     if (!f.is_open()) return "";
//     std::ostringstream buf;
//     buf << f.rdbuf();
//     return buf.str();
// }


//replace html element placeholders in index.html 
//to data fetched from our Database
    void replace_html(std::string& str, const std::string& old, const std::string& replacement){
        if(old.empty())
            return;

        size_t pos = 0;
        while ((pos = str.find(old, pos)) != std::string::npos){
            str.replace(pos, old.length(), replacement);
            pos += replacement.length();
        }
    }


//reads the content of index.html and inserts the profile data fetched from the database
//and if non-existent it gives it predefined default profile data 
std::string create_profile_page(sqlite3* database, const std::string& username){
    std::ifstream file("./ui/Profile/index.html");
    if (!file.is_open())
        return "Not found";

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string html = buffer.str();

    hoot::db::ProfileData p;
    if (!hoot::db::load_profile(database, username, p)){
        p = { username, username, "/media/avatar/smile.png", "", "#dda0dd", "" };
    }

    std::string posts_html;
    auto posts = hoot::db::load_posts(database, username);
    for (const auto& post : posts) {
        posts_html +=
            "<div class=\"hoots-post\">"
            "<div class=\"Hoot-content\">"
            "<div class=\"hoot-avatar\">"
            "<img src=\"" + escape_html(p.avatar_url) + "\" alt=\"Avatar\">"
            "</div>"
            "<div class=\"post-body\">"
            "<div class=\"post-header\">"
            "<strong>" + escape_html(p.display_name) + "</strong>"
            "<span>@" + escape_html(p.username) + "@hoot.sdu.dk</span>"
            "</div>"
            "<div class=\"hoot-text\">"
            "<p>" + escape_html(post.content) + "</p>"
            "</div>"
            "</div>"
            "</div>"
            "</div>";};

    if (posts_html.empty()) {
        posts_html = "<div class=\"Hoots\"><div class=\"Hoot-content\"><div class=\"hoot-text\"><p>Nothing here yet</p></div></div></div>";
    }

        replace_html(html, "_username_", escape_html(p.username));
        replace_html(html, "_display_name_", escape_html(p.display_name));
        replace_html(html, "_bio_", escape_html(p.bio));
        replace_html(html, "_avatar_url_", escape_html(p.avatar_url));
        replace_html(html, "_cover_url_", escape_html(p.cover_url));
        replace_html(html, "_background_url_", escape_html(p.background_url));
        replace_html(html, "_posts_feed_", posts_html);

        return  html;
    }


std::string create_home(sqlite3* database, const std::string& username){
    std::ifstream file("./ui/home/index.html");
    if (!file.is_open())
        return "Not found";

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string html = buffer.str();

    hoot::db::ProfileData p;
    if (!hoot::db::load_profile(database, username, p)){
        p = { username, username, "/media/avatar/smile.png", "", "#dda0dd", "" };
    }

    std::string posts_html;
    auto posts = hoot::db::load_posts(database, username);
    for (const auto& post : posts) {
        posts_html +=
            "<div class=\"hoots-post\">"
            "<div class=\"Hoot-content\">"
            "<div class=\"hoot-avatar\">"
            "<img src=\"" + escape_html(p.avatar_url) + "\" alt=\"Avatar\">"
            "</div>"
            "<div class=\"post-body\">"
            "<div class=\"post-header\">"
            "<strong>" + escape_html(p.display_name) + "</strong>"
            "<span>@" + escape_html(p.username) + "@hoot.sdu.dk</span>"
            "</div>"
            "<div class=\"hoot-text\">"
            "<p>" + escape_html(post.content) + "</p>"
            "</div>"
            "</div>"
            "</div>"
            "</div>";};

    if (posts_html.empty()) {
        posts_html = "<div class=\"Hoots\"><div class=\"Hoot-content\"><div class=\"hoot-text\"><p>Nothing here yet</p></div></div></div>";
    }

        replace_html(html, "_username_", escape_html(p.username));
        replace_html(html, "_display_name_", escape_html(p.display_name));
        replace_html(html, "_bio_", escape_html(p.bio));
        replace_html(html, "_avatar_url_", escape_html(p.avatar_url));
        replace_html(html, "_cover_url_", escape_html(p.cover_url));
        replace_html(html, "_background_url_", escape_html(p.background_url));
        replace_html(html, "_posts_feed_", posts_html);

        return  html;
    }


    // size_t pos;
    //
    //     pos = html.find("_username_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_username_").length(), p.username);
    //
    //     }
    //
    //     pos = html.find("_display_name_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_display_name_").length(), p.display_name);
    //
    //     }
    //
    //     pos = html.find("_bio_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_bio_").length(), p.bio);
    //
    //     }
    //
    //     pos = html.find("_avatar_url_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_avatar_url_").length(), p.avatar_url);
    //
    //     }
    //
    //     pos = html.find("_cover_url_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_cover_url_").length(), p.cover_url);
    //
    //     }
    //
    //     pos = html.find("_background_url_");
    //     if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_background_url_").length(), p.background_url);
    //
    //     }
    //
    //     pos = html.find("_posts_feed_");
    //      if (pos != std::string::npos) {
    //         html.replace(pos, std::string("_posts_feed_").length(), posts_html);
        // }
        // pos = html.find("_custom_css_");
        // if (pos != std::string::npos) {
        //     html.replace(pos, std::string("_custom_css_").length(), p.custom_css);
        //
        // }

//checks incoming activity, if the request is missing any elements it wont pass
//if the instance doesn't inforce a geolocation policy everything will pass, 
//otherwise, if there is a policy in the database, the engine and Evaluator
//checks whether the request  matches the policy and sends a message if accepted or not
//
//



static std::string get_session_cookie(const httplib::Request& req) {
    if (!req.has_header("Cookie")) return "";

    std::string cookies = req.get_header_value("Cookie");
    const std::string key = "hoot_session=";

    size_t pos = cookies.find(key);
    if (pos == std::string::npos) return "";

    pos += key.size();

    size_t end = cookies.find(';', pos);

    return cookies.substr(
        pos,
        end == std::string::npos ? std::string::npos : end - pos
    );
}

static bool require_auth(
    const httplib::Request& req,
    std::string& username
) {
    if (!g_server_instance) return false;

    std::string token = get_session_cookie(req);
    if (token.empty()) return false;

    std::string token_hash =
        hoot::auth::hash_session_token(token);

    if (token_hash.empty()) return false;

    auto now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now()
    );

    return hoot::db::load_session(
        g_server_instance->db_,
        token_hash,
        username,
        static_cast<long long>(now)
    );
}

static void json_response(
    httplib::Response& res,
    int status,
    const json& body
) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

void handle_register(
    const httplib::Request& req,
    httplib::Response& res
) {
    if (!g_server_instance) {
        res.status = 500;
        res.set_content("Server unavailable", "text/plain");
        return;
    }

    if (!req.has_param("username") ||
        !req.has_param("password")) {

        res.status = 400;
        res.set_content("Missing fields", "text/plain");
        return;
    }

    std::string username = req.get_param_value("username");
    std::string password = req.get_param_value("password");

    if (username.size() < 3 || username.size() > 24 ||
        password.size() < 8 || password.size() > 128) {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    for (unsigned char c : username) {
        if (!std::isalnum(c) && c != '_') {
            res.set_redirect("/Sign-in/index.html", 303);
            return;
        }
    }

    std::string lower_username;
    for (unsigned char c : username) {
        lower_username += static_cast<char>(std::tolower(c));
    }

    if (lower_username == "feed" ||
        lower_username == "login" ||
        lower_username == "register" ||
        lower_username == "logout" ||
        lower_username == "inbox") {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    std::string password_hash;

    if (!hoot::auth::hash_password(password, password_hash)) {
        res.status = 500;
        res.set_content("Password hashing failed", "text/plain");
        return;
    }

    if (!hoot::db::create_user(
        g_server_instance->db_,
        username,
        password_hash
    )) {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    res.set_redirect("/Sign-in/index.html", 303);
}

void handle_login(
    const httplib::Request& req,
    httplib::Response& res
) {
    if (!g_server_instance) {
        res.status = 500;
        res.set_content("Server unavailable", "text/plain");
        return;
    }

    if (!req.has_param("username") ||
        !req.has_param("password")) {

        res.status = 400;
        res.set_content("Missing fields", "text/plain");
        return;
    }

    std::string username = req.get_param_value("username");
    std::string password = req.get_param_value("password");

    if (username.empty() || password.empty()) {
        res.status = 400;
        res.set_content("Invalid request", "text/plain");
        return;
    }



    std::string password_hash;

    if (!hoot::db::load_password_hash(
        g_server_instance->db_,
        username,
        password_hash
    )) {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    if (!hoot::auth::verify_password(password, password_hash)) {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    std::string token = hoot::auth::generate_session_token();

    if (token.empty()) {
        res.status = 500;
        res.set_content("Session generation failed", "text/plain");
        return;
    }

    std::string token_hash = hoot::auth::hash_session_token(token);

    if (token_hash.empty()) {
        res.status = 500;
        res.set_content("Session generation failed", "text/plain");
        return;
    }

    auto now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now()
    );

    long long expires_at = now + (60 * 60 * 24);

    if (!hoot::db::create_session(
        g_server_instance->db_,
        token_hash,
        username,
        expires_at
    )) {
        res.status = 500;
        res.set_content("Session creation failed", "text/plain");
        return;
    }

    res.set_header(
        "Set-Cookie",
        "hoot_session=" + token +
        "; HttpOnly; SameSite=Lax; Path=/; Max-Age=86400"
    );

    res.set_redirect("/feed", 303);
}

void handle_me(
    const httplib::Request& req,
    httplib::Response& res
) {
    std::string username;

    if (!require_auth(req, username)) {
        json_response(res, 401, {
            {"authenticated", false}
        });
        return;
    }

    json_response(res, 200, {
        {"authenticated", true},
        {"username", username}
    });
}


void handle_logout(
    const httplib::Request& req,
    httplib::Response& res
) {
    std::string token = get_session_cookie(req);

    if (!token.empty() && g_server_instance) {
        std::string token_hash =
            hoot::auth::hash_session_token(token);

        if (!token_hash.empty()) {
            hoot::db::delete_session(
                g_server_instance->db_,
                token_hash
            );
        }
    }

    res.set_header(
        "Set-Cookie",
        "hoot_session=; HttpOnly; SameSite=Lax; Path=/; Max-Age=0"
    );

    res.set_redirect("/Sign-in/index.html", 303);
}

void handle_inbox(const httplib::Request& req, httplib::Response& res) {
    std::cout << "Received incoming activity from ActivityPub\n";

    json j = json::parse(req.body, nullptr, false);

    if (j.is_discarded() ||
        !j.contains("location") ||
        !j.contains("id") ||
        !j.contains("content") ||
        !j.contains("username")) {

        res.status = 400;
        res.set_content(
            "{\"status\":\"error\",\"reason\":\"invalid json or missing fields\"}",
            "application/json"
        );
        return;
    }

    if (!j["id"].is_string() ||
    !j["content"].is_string() ||
    !j["username"].is_string() ||
    !j["location"].is_object() ||
    !j["location"].contains("lat") ||
    !j["location"].contains("lon") ||
    !j["location"]["lat"].is_number() ||
    !j["location"]["lon"].is_number()) {

        res.status = 400;
        res.set_content(
                "{\"status\":\"error\",\"reason\":\"invalid field types\"}",
                "application/json"
                );
        return;
    }

    std::string post_id = j["id"].get<std::string>();
    std::string content = j["content"].get<std::string>();
    std::string username = j["username"].get<std::string>();

    hoot::core::Location incoming_loc {
        j["location"]["lat"].get<double>(),
            j["location"]["lon"].get<double>()
    };

    if (post_id.empty() || username.empty() || content.empty()) {
        res.status = 400;
        res.set_content(
                "{\"status\":\"error\",\"reason\":\"empty required field\"}",
                "application/json"
                );
        return;
    }

    if (!g_server_instance || !g_server_instance->policy_) {
        res.status = 403;
        res.set_content(
            "{\"status\":\"rejected\",\"reason\":\"No geographic policy configured\"}",
            "application/json"
        );
        return;
    }

    hoot::core::PostService post_service(
        g_server_instance->db_,
        *g_server_instance->policy_
    );

    auto decision = post_service.submitPost(
        post_id,
        content,
        username,
        incoming_loc
    );

    if (decision.allowed) {
        res.status = 200;
        res.set_content(
            "{\"status\":\"Accepted\",\"message\":\"Location verified successfully.\"}",
            "application/json"
        );

        std::cout << "Post accepted by location policy.\n";
    } else {
        res.status = 403;
        res.set_content(
            "{\"status\":\"Rejected\",\"reason\":\"" +
            decision.rejection_reason + "\"}",
            "application/json"
        );

        std::cout << "Post rejected: "
                  << decision.rejection_reason << "\n";
    }
}



//handles incoming requests to check a specific user's profile
void handle_profile(const httplib::Request& req, httplib::Response& res){
    std::string uname = req.path_params.at("username");
    
    if (!g_server_instance) {
        res.status = 500;
        res.set_content("server error", "text/plain");
        return ;
    }

    std::string html = create_profile_page(g_server_instance->db_, uname);
    res.set_content(html, "text/html");
}
void handle_post(
    const httplib::Request& req,
    httplib::Response& res
) {
    std::string username;

    if (!require_auth(req, username)) {
        res.set_redirect("/Sign-in/index.html", 303);
        return;
    }

    if (!g_server_instance || !g_server_instance->policy_) {
        res.status = 403;
        res.set_content("No geographic policy configured", "text/plain");
        return;
    }

    if (!req.has_param("content") ||
        !req.has_param("lat") ||
        !req.has_param("lon")) {
        res.status = 400;
        res.set_content("Missing fields", "text/plain");
        return;
    }

    std::string content = req.get_param_value("content");

    if (content.empty() || content.size() > 500) {
        res.set_redirect("/feed", 303);
        return;
    }

    double lat = 0;
    double lon = 0;

    try {
        lat = std::stod(req.get_param_value("lat"));
        lon = std::stod(req.get_param_value("lon"));
    } catch (...) {
        res.status = 400;
        res.set_content("Invalid coordinates", "text/plain");
        return;
    }

    std::string post_id = hoot::auth::generate_session_token();

    hoot::core::Location loc{lat, lon};

    hoot::core::PostService post_service(
        g_server_instance->db_,
        *g_server_instance->policy_
    );

    auto decision = post_service.submitPost(
        post_id,
        content,
        username,
        loc
    );

    if (!decision.allowed) {
        res.status = 403;
        res.set_content(decision.rejection_reason, "text/plain");
        return;
    }

    res.set_redirect("/feed", 303);
}

void handle_home(
    const httplib::Request& req,
    httplib::Response& res
) {
    std::string username;

    if (!require_auth(req, username)) {
        res.set_redirect("/Sign-in/index.html");
        return;
    }

    if (!g_server_instance) {
        res.status = 500;
        res.set_content("Server error", "text/plain");
        return;
    }

    std::string html = create_home(
        g_server_instance->db_,
        username
    );

    res.set_content(html, "text/html");
}

namespace hoot {
  namespace network {

    //load policies over the network 
    server::server(int port, sqlite3* db) : port_(port), db_(db) {
        auto policies = db::load_policies(db_);
        if (!policies.empty()) {
            policy_ = policies.front();
            std::cout << "Loaded geographic policy: "
                << policy_->id << "\n";
        } else {
            policy_ = std::nullopt;
            std::cout << "WARNING: No geographic policy configured. "
                << "All incoming posts will be rejected.\n";
        }
        g_server_instance = this;
    }

//starts the server and handles redirections and mounting
void server::start() {
        httplib::Server svr;

        svr.Post("/inbox", handle_inbox);

        svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
                res.set_redirect("/Sign-in/index.html");
                });

        // svr.Get("/Profile", [](const httplib::Request&, httplib::Response& res) {
        //         res.set_redirect("/Profile/index.html");
        //         });
        //
        // svr.Get("/home", [](const httplib::Request&, httplib::Response& res) {
        //         res.set_redirect("/home/index.html");
        //         });
        //
        // svr.Get("/profile/:username", handle_profile);
        svr.Get("/feed", handle_home);
        svr.Get("/:username", handle_profile);
        svr.Post("/register", handle_register);
        svr.Post("/login", handle_login);
        svr.Post("/logout", handle_logout);
        svr.Post("/post", handle_post);

        if (!svr.set_mount_point("/", "./ui")) {
            std::cerr << "Mount point failed: ./ui not found (wrong working directory?)\n";
        }

        std::cout << "Hoot server starting on port " << port_ << "...\n";
        svr.listen("0.0.0.0", port_);
        }
    
    }

}
