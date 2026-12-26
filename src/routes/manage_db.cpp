#include "routes.hpp"

void Routes::add_server(struct mg_connection* c, struct mg_http_message* hm) {
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }
    
    if (!body.contains("name") || !body["name"].is_string()
    || !body.contains("type") || !body["type"].is_number_integer()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if(!users_.is_allowed(id, "servers", "create")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    string name = body["name"];
    int typesv = body["type"];
    servers_.add_server_live(name, typesv);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::add_user(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }


    if (!body.contains("name") || !body["name"].is_string()
    || !body.contains("level") || !body["level"].is_number_integer()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    if(!users_.is_allowed(id, "users", "create")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }
    string name = body["name"];
    int lvl = body["level"];
    users_.add_user_live(name, lvl);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}