#pragma once
#include "mongoose.h"
#include "utils.hpp"
#include "databases/db_primary.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <array>
#include <json.hpp>
#include "databases/names.hpp"
#include "databases/wake.hpp"
#include "databases/ram_states.hpp"
using namespace std;
using json = nlohmann::json;
//ou fuck i should have made classes for some the server database too...
//eh too late now, it's just messier not "wrong"
//nvm i am making clases for everything now

//yeah i upgraded to unordered_map
//and no i will not change the parser for confg files
//oh it looks like i added nlohmann json

struct auth_valid{
    string auth;
    bool r=0;
};

class Routes{
    public:
        Routes(const startup_config& config, Server_db& servers, User_db& users, Name_db& type_names, Name_db& level_names,
        Wake_db& wake, State_db& states);

        using Handler = void (Routes::*)(mg_connection* c, mg_http_message* hm);

        struct Entry {
            string_view method;
            string_view uri_pattern;
            Handler handler;
        };
    
        void send(struct mg_connection* c, struct mg_http_message* hm);
    private:
        const startup_config& config_;
        Server_db& servers_;
        User_db& users_;
        Name_db& type_names_;
        Name_db& level_names_;
        Wake_db& wake_;
        State_db& states_;
        bool is_valid(struct mg_connection* c, struct mg_http_message* hm, const string& id, bool target=0, bool send_err=true);
        optional<json> get_body(mg_connection* c, mg_http_message* hm, bool send_err=true);
        auth_valid return_is_valid(struct mg_connection* c, struct mg_http_message* hm, const string &id, bool target=0, bool send_err=true);

        void health(mg_connection* c, mg_http_message* hm);
        void add_server(mg_connection* c, mg_http_message* hm);
        void add_user(mg_connection* c, mg_http_message* hm);
        void delete_server(mg_connection* c, mg_http_message* hm);
        void delete_user(mg_connection* c, mg_http_message* hm);
        //for list servers/users just list dir and hope for the best
        void list_servers(mg_connection* c, mg_http_message* hm);
        void list_users(mg_connection* c, mg_http_message* hm);

        void ping_yourself(mg_connection* c, mg_http_message* hm);
        void is_online(mg_connection* c, mg_http_message* hm);

        void set_name(mg_connection* c, mg_http_message* hm);
        void delete_name(mg_connection* c, mg_http_message* hm);
        void get_names_size(mg_connection* c, mg_http_message* hm);
        void get_name_list(mg_connection* c, mg_http_message* hm);
        void get_name(mg_connection* c, mg_http_message* hm);
        
        void make_wake_config(mg_connection* c, mg_http_message* hm);
        void add_wake_access(mg_connection* c, mg_http_message* hm);
        void remove_wake_access(mg_connection* c, mg_http_message* hm);
        void add_wake_mac(mg_connection* c, mg_http_message* hm);
        void remove_wake_mac(mg_connection* c, mg_http_message* hm);
        void list_mac(mg_connection* c, mg_http_message* hm);

        void state_remove(mg_connection* c, mg_http_message* hm);
        void state_add_access(mg_connection* c, mg_http_message* hm);
        void state_remove_access(mg_connection* c, mg_http_message* hm);
        void get_state_value(mg_connection* c, mg_http_message* hm);
        void set_state_value(mg_connection* c, mg_http_message* hm);
        static const array<Entry, 25> routes_;
};