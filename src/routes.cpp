#include "routes.hpp"
#include "utils.hpp"
#include <vector>
#include <string>
#include <string_view>
#include <iostream>
using namespace std;

const array<Routes::Entry, 2> Routes::routes_{{
    {"GET",  "/health",     &Routes::health},
    {"POST", "/add_server", &Routes::add_server},
}};

void Routes::send(struct mg_connection* c, struct mg_http_message* hm) {
    for (const auto& route : routes_) {
        mg_str method_pat{const_cast<char*>(route.method.data()), route.method.size()};
        mg_str uri_pat{const_cast<char*>(route.uri_pattern.data()), route.uri_pattern.size()};
        if (mg_match(hm->method, method_pat, nullptr) &&
            mg_match(hm->uri, uri_pat, nullptr)) {
            (this->*(route.handler))(c, hm);
            return;
        }
    }
    mg_http_reply(c, 404, "", "Not found\n");
}

Routes::Routes(const startup_config& config, Server_db& servers, User_db& users)
    : config_(config), servers_(servers), users_(users) {
}

void Routes::health(mg_connection* c, mg_http_message* hm) {
    (void) hm;
    mg_http_reply(c, 200, "Content-Type: application/json\r\n", "{\"ok\":true}\n");
}

is_valid_rsp Routes::is_valid(struct mg_connection* c, struct mg_http_message* hm, bool send_err){
    is_valid_rsp out;

    struct mg_str* auth_hdr = mg_http_get_header(hm, "Authorization");
    if (auth_hdr == nullptr || auth_hdr->len == 0) {
        if(send_err){
            mg_http_reply(c, 401, "Content-Type: application/json\r\n",
                      "{\"error\":\"missing_auth\"}\n");
        }
        return out;
    }

    string_view auth_view(auth_hdr->buf, auth_hdr->len);
    constexpr string_view prefix = "Bearer ";
    if (auth_view.rfind(prefix, 0) == 0) {
        auth_view.remove_prefix(prefix.size());
    }
    string auth(auth_view);

    int id_len = 0;
    int id_off = mg_json_get(hm->body, "$.id", &id_len);

    if (id_off < 0 || id_len < 2 || hm->body.buf[id_off] != '"') {
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        }
        return out;
    }
    string id(hm->body.buf + id_off + 1, static_cast<size_t>(id_len - 2));

    if(auth.empty() || id.empty()){
        if(send_err){
            mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"empty_fields\"}\n");
        }
        return out;
    }
    out.rsp=users_.is_valid(id, auth);
    out.id=id;
    return out;
}

req_body Routes::get_vars(struct mg_http_message* hm, vector<string>&input){
    req_body out;
    if(hm == nullptr || hm->body.buf == nullptr){
        for(size_t i=0; i<input.size();i++){
            out.missing.push_back(input[i]);
        }
        return out;
    }
    for(size_t i=0; i<input.size();i++){
        int len = 0;
        string name = string("$.")+input[i];
        int off = mg_json_get(hm->body, name.c_str(), &len);
        if(off < 0 || len <= 0 || static_cast<size_t>(off + len) > hm->body.len){
            out.missing.push_back(input[i]);
            continue;
        }
        if(len == 4 && strncmp(hm->body.buf + off, "null", 4) == 0){
            out.values.insert({input[i], ""});
        }else if(hm->body.buf[off] == '"'){
            char* raw = mg_json_get_str(hm->body, name.c_str());
            if(raw == nullptr){
                out.missing.push_back(input[i]);
            }else{
                string res(raw);
                mg_free(raw);
                out.values.insert({input[i], res});
            }
        }else{
            string res(hm->body.buf + off, static_cast<size_t>(len));
            out.values.insert({input[i], res});
        }
    }
    return out;
}

void Routes::add_server(struct mg_connection* c, struct mg_http_message* hm) {
    if (!mg_match(hm->method, mg_str("POST"), NULL)) {
        mg_http_reply(c, 405, "Content-Type: application/json\r\n","{\"error\":\"method_not_allowed\"}\n");
        return;
    }
    is_valid_rsp r= is_valid(c, hm);
    if(r.rsp==0){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    vector<string>need={"name"};
    req_body body = get_vars(hm, need);
    if(body.missing.size()!=0){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"empty_fields\"}\n");
        return;
    }

    if(body.values.find("name") == body.values.end()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if(!users_.is_allowed(r.id, "servers", "create")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    servers_.add_server(body.values["name"]);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}