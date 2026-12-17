#include "../include/db.hpp"
#include "nlohmann/json.hpp"
#include <string>

namespace hoot {
  namespace db {

    using json = nlohmann::json;

    sqlite3* init(const char* path) {
      sqlite3* db = nullptr;
      ///attempts to open or create a database file
      if (sqlite3_open(path, &db) != SQLITE_OK) return nullptr;

      sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);


      ///define core schemas/tables
      const char* schema =
        "CREATE TABLE IF NOT EXISTS policies ("
        "id TEXT PRIMARY KEY CHECK (id = 'instance_policy'), uri TEXT, type INT, lat REAL, lon REAL, rad REAL, vertices TEXT);"
        "CREATE TABLE IF NOT EXISTS posts ("
        "   id TEXT PRIMARY KEY, content TEXT, policy_id TEXT, username TEXT,"
        "   FOREIGN KEY(policy_id) REFERENCES policies(id));"
        "CREATE TABLE IF NOT EXISTS profiles ("
        "  username TEXT PRIMARY KEY, display_name TEXT, bio TEXT, avatar_url TEXT, cover_url TEXT, background_url TEXT, custom_css TEXT);";
           

      //run schema init script
      sqlite3_exec(db, schema, nullptr, nullptr, nullptr);
      return db;
    }

    ////policies  
    bool save_policy(sqlite3* db, const core::InstancePolicy& p) {
        const char* sql = "INSERT INTO policies VALUES (?, ?, ?, ?, ?, ?, ?);";
        sqlite3_stmt* stmt;

      //prpevents sql injections
      if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

      //serialize boundary vertices to json array string
      json j_vert = json::array();
      size_t v_count = p.boundary_polygon.vertices.size();
      for (size_t i = 0; i < v_count; i++) {
        json pt = json::array({p.boundary_polygon.vertices[i].lat, p.boundary_polygon.vertices[i].lon});
        j_vert.push_back(pt);
      }
      std::string verts_str = j_vert.dump();


      ///binding c++ structs to sql parameters
      sqlite3_bind_text(stmt, 1, "instance_policy", -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 2, p.places_pub_uri.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_int(stmt, 3, static_cast<int>(p.type));
      sqlite3_bind_double(stmt, 4, p.center.lat);
      sqlite3_bind_double(stmt, 5, p.center.lon);
      sqlite3_bind_double(stmt, 6, p.radius_km);
      sqlite3_bind_text(stmt, 7, verts_str.c_str(), -1, SQLITE_TRANSIENT);

      bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
      sqlite3_finalize(stmt);
      return ok;
    }


    std::vector<core::InstancePolicy> load_policies(sqlite3* db) {
      std::vector<core::InstancePolicy> list;
      const char* sql = "SELECT id, uri, type, lat, lon, rad, vertices FROM policies;";
      sqlite3_stmt* stmt;



      if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        //step through each row in the query
        while (sqlite3_step(stmt) == SQLITE_ROW) {
          core::InstancePolicy p;
          p.id = (const char*)sqlite3_column_text(stmt, 0);
          p.places_pub_uri = (const char*)sqlite3_column_text(stmt, 1);
          p.type = static_cast<core::PolicyType>(sqlite3_column_int(stmt, 2));
          p.center.lat = sqlite3_column_double(stmt, 3);
          p.center.lon = sqlite3_column_double(stmt, 4);
          p.radius_km = sqlite3_column_double(stmt, 5);


          ///deserialize vertices from json text column
          const unsigned char* verts_text = sqlite3_column_text(stmt, 6);
          if (verts_text) {
            std::string verts_json_str(reinterpret_cast<const char*>(verts_text));
            json j_vert = json::parse(verts_json_str, nullptr, false);
            if (!j_vert.is_discarded() && j_vert.is_array()) {
              p.boundary_polygon.vertices.clear();
              size_t v_size = j_vert.size();
              for (size_t i = 0; i < v_size; i++){
                if (j_vert[i].is_array() && j_vert[i].size() >= 2) {
                  core::Location loc;
                  loc.lat = j_vert[i][0].get<double>();
                  loc.lon = j_vert[i][1].get<double>();
                  p.boundary_polygon.vertices.push_back(loc);   
                }
              } 
            } 
          }
          list.push_back(p);
        }
      }
      sqlite3_finalize(stmt);
      return list;
    }

    //posts
    bool save_post(sqlite3* db, const std::string& post_id, const std::string& content, const std::string& policy_id, const std::string& username) {
      const char* sql = "INSERT INTO posts VALUES (?, ?, ?, ?);"; 
      sqlite3_stmt* stmt;

      //prpevents sql injections
      if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;


      ///binding c++ structs to sql parameters
      sqlite3_bind_text(stmt, 1, post_id.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 2, content.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 3, policy_id.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 4, username.c_str(), -1, SQLITE_STATIC);

      bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
      sqlite3_finalize(stmt);
      return ok;
    }

    std::vector<core::PostRecord> load_posts(sqlite3* db, const std::string& username) {
        std::vector<core::PostRecord> list;
        const char* sql = "SELECT id, content, policy_id FROM posts WHERE username=?;";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {

            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
            //step through each row in the query 
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                core::PostRecord post;
                post.id = (const char*)sqlite3_column_text(stmt, 0);
                post.content= (const char*)sqlite3_column_text(stmt, 1);
                post.policy_id= (const char*)sqlite3_column_text(stmt, 2);
                list.push_back(post);
            }
        }
        sqlite3_finalize(stmt);
        return list;
    }

    //profile
    //saves profile into database
    bool save_profile(sqlite3* db, const ProfileData& p) {
      const char* sql = "INSERT OR REPLACE INTO profiles (username, display_name, bio, avatar_url, background_url, cover_url) VALUES (?, ?, ?, ?, ?, ?);"; 
      sqlite3_stmt* stmt;

      //prpevents sql injections
      if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;


      ///binding c++ structs to sql parameters
      sqlite3_bind_text(stmt, 1, p.username.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 2, p.display_name.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 3, p.bio.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 4, p.avatar_url.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 5, p.cover_url.c_str(), -1, SQLITE_STATIC);
      sqlite3_bind_text(stmt, 6, p.background_url.c_str(), -1, SQLITE_STATIC);
      // sqlite3_bind_text(stmt, 7, p.custom_css.c_str(), -1, SQLITE_STATIC);

      bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
      sqlite3_finalize(stmt);
      return ok;
    }


    //loads profile from database
      bool load_profile(sqlite3* db, const std::string username, ProfileData& p){
      const char* sql = "SELECT username, display_name, bio, avatar_url, background_url, cover_url FROM profiles WHERE username = ?;";
      sqlite3_stmt* stmt;
      if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
      sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
      bool found = false;
      if (sqlite3_step(stmt) == SQLITE_ROW) { 
          p.username  = (const char*)sqlite3_column_text(stmt, 0);
          p.display_name= (const char*)sqlite3_column_text(stmt, 1);
          p.bio= (const char*)sqlite3_column_text(stmt, 2);
          p.avatar_url= (const char*)sqlite3_column_text(stmt, 3);
          p.cover_url= (const char*)sqlite3_column_text(stmt, 4);
          p.background_url= (const char*)sqlite3_column_text(stmt, 5);
          // p.custom_css= (const char*)sqlite3_column_text(stmt, 6);
          found = true;
        }
      sqlite3_finalize(stmt);
      return found;
    }
    void close(sqlite3* db) {
      if (db) sqlite3_close(db);
    }
  }
}
