#include "routes.hpp"
#include "utils.hpp"
#include <vector>
#include <string>
#include <string_view>
#include <iostream>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

const array<Routes::Entry, 25> Routes::routes_{{
    {"GET",  "/health",     &Routes::health},
    {"POST", "/api/add_server", &Routes::add_server},
    {"POST", "/api/add_user", &Routes::add_user},
    {"POST", "/api/delete_server", &Routes::delete_server},
    {"POST", "/api/delete_user", &Routes::delete_user},

    {"GET", "/api/list_servers", &Routes::list_servers},
    {"GET", "/api/list_users", &Routes::list_users},

    {"POST", "/api/ping_yourself", &Routes::ping_yourself},
    {"GET", "/api/is_online", &Routes::is_online},

    {"POST", "/api/set_name", &Routes::set_name},
    {"POST", "/api/delete_name", &Routes::delete_name},
    {"GET", "/api/get_names_size", &Routes::get_names_size},
    {"GET", "/api/get_name_list", &Routes::get_name_list},
    {"GET", "/api/get_name", &Routes::get_name},

    {"POST", "/api/make_wake_config", &Routes::make_wake_config},
    {"POST", "/api/add_wake_access", &Routes::add_wake_access},
    {"POST", "/api/remove_wake_access", &Routes::remove_wake_access},
    {"POST", "/api/add_wake_mac", &Routes::add_wake_mac},
    {"POST", "/api/remove_wake_mac", &Routes::remove_wake_mac},
    {"GET", "/api/list_mac", &Routes::list_mac},

    {"POST", "/api/state_remove", &Routes::state_remove},
    {"POST", "/api/state_add_access", &Routes::state_add_access},
    {"POST", "/api/state_remove_access", &Routes::state_remove_access},
    {"GET", "/api/get_state_value", &Routes::get_state_value},
    {"POST", "/api/set_state_value", &Routes::set_state_value},
}};

void Routes::send(struct mg_connection* c, struct mg_http_message* hm) {
    bool uri_matched = false;

    for (const auto& route : routes_) {
        mg_str method_pat{const_cast<char*>(route.method.data()), route.method.size()};
        mg_str uri_pat{const_cast<char*>(route.uri_pattern.data()), route.uri_pattern.size()};
        if (mg_match(hm->uri, uri_pat, nullptr)) {
            uri_matched = true;
            if (mg_match(hm->method, method_pat, nullptr)) {
                try{
                    (this->*(route.handler))(c, hm);
                }
                catch(const exception&e){
                    cerr<<"ERROR: Exception in route: "<<route.uri_pattern<<" : "<<e.what()<<endl;
                    mg_http_reply(c, 500, "Content-Type: application/json\r\n", "{\"error\":\"internal_server_error\"}\n");
                }
                catch(...){
                    cerr<<"Unknown exception in route: "<<route.uri_pattern<<endl;
                    mg_http_reply(c, 500, "Content-Type: application/json\r\n", "{\"error\":\"internal_server_error\"}\n");
                }
                return;
            }
        }
    }
    if (uri_matched) {
        mg_http_reply(c, 405, "Content-Type: application/json\r\n","{\"error\":\"method_not_allowed\"}\n");
        return;
    }

    mg_http_reply(c, 404, "", "Not found\n");
}

Routes::Routes(const startup_config& config, Server_db& servers, User_db& users, Name_db& type_names, Name_db& level_names,
    Wake_db& wake, State_db& states)
    : config_(config), servers_(servers), users_(users), type_names_(type_names), level_names_(level_names),
    wake_(wake), states_(states) {
}

void Routes::health(mg_connection* c, mg_http_message* hm) {
    (void) hm;
    mg_http_reply(c, 200, "Content-Type: application/json\r\n", "{\"ok\":true}\n");
}

bool Routes::is_valid(struct mg_connection* c, struct mg_http_message* hm, const string &id, bool target, bool send_err){
    struct mg_str* auth_hdr = mg_http_get_header(hm, "Authorization");
    if (auth_hdr == nullptr || auth_hdr->len == 0) {
        if(send_err){
            mg_http_reply(c, 401, "Content-Type: application/json\r\n",
                      "{\"error\":\"missing_auth\"}\n");
        }
        return 0;
    }

    string_view auth_view = trim_sv(string_view(auth_hdr->buf, auth_hdr->len));
    constexpr string_view prefix = "Bearer ";

    if (auth_view.rfind(prefix, 0) != 0) {//FOR README: CASE SENSITIVE. NOW LOWERCASE B
        if (send_err) {
            mg_http_reply(c, 401, "Content-Type: application/json\r\n",
                        "{\"error\":\"invalid_auth_scheme\"}\n");
        }
        return false;
    }

    auth_view.remove_prefix(prefix.size());
    auth_view = trim_sv(auth_view);
    string auth(auth_view);

    if(auth.empty() || id.empty()){
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"empty_fields\"}\n");
        }
        return 0;
    }
    if(target==0){
        return users_.is_valid(id, auth);
    }else if(target==1){
        return servers_.is_valid(id, auth);
    }
    return 0;
}

optional<json> Routes::get_body(mg_connection* c, mg_http_message* hm, bool send_err){
    if (hm == nullptr || hm->body.buf == nullptr || hm->body.len == 0) {
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_json\"}\n");
        }
        return nullopt;
    }
    try {
        json j = json::parse(hm->body.buf, hm->body.buf + hm->body.len);
        if (!j.is_object()) {
            if(send_err){
                mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
            }
            return nullopt;
        }
        return j;
    } catch (const json::parse_error&) {
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_json\"}\n");
        }
        return nullopt;
    }
}

auth_valid Routes::return_is_valid(struct mg_connection* c, struct mg_http_message* hm, const string &id, bool target, bool send_err){
    auth_valid out;
    struct mg_str* auth_hdr = mg_http_get_header(hm, "Authorization");
    if (auth_hdr == nullptr || auth_hdr->len == 0) {
        if(send_err){
            mg_http_reply(c, 401, "Content-Type: application/json\r\n",
                      "{\"error\":\"missing_auth\"}\n");
        }
        return out;
    }

    string_view auth_view = trim_sv(string_view(auth_hdr->buf, auth_hdr->len));
    constexpr string_view prefix = "Bearer ";

    if (auth_view.rfind(prefix, 0) != 0) {//FOR README: CASE SENSITIVE. NOW LOWERCASE B
        if (send_err) {
            mg_http_reply(c, 401, "Content-Type: application/json\r\n",
                        "{\"error\":\"invalid_auth_scheme\"}\n");
        }
        return out;
    }

    auth_view.remove_prefix(prefix.size());
    auth_view = trim_sv(auth_view);
    string auth(auth_view);

    if(auth.empty() || id.empty()){
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"empty_fields\"}\n");
        }
        return out;
    }
    if(target==0){
        out.r= users_.is_valid(id, auth);
        out.auth=auth;
        return out;
    }else if(target==1){
        out.r= servers_.is_valid(id, auth);
        out.auth=auth;
        return out;
    }
    return out;
}