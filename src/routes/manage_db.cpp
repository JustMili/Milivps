#include "routes.hpp"

void Routes::add_server(struct mg_connection* c, struct mg_http_message* hm) {
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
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
        return;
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

void Routes::delete_server(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    if (!body.contains("server_id") || !body["server_id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    if(!users_.is_allowed(id, "servers", "delete")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    string sv_id = body["server_id"];
    servers_.delete_server(sv_id);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::delete_user(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    if (!body.contains("user_id") || !body["user_id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    if(!users_.is_allowed(id, "users", "delete")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    string usr_id = body["user_id"];
    users_.delete_user(usr_id);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::ping_yourself(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id, 1);//1 so it checks teh server auth
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    servers_.update_timestamp(id);
    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::is_online(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id, 1);//1 so it checks teh server auth
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    bool online = servers_.is_online(id);
    if(online){
        mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"online\":true}\n");
    }else{
        mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"online\":false}\n");
    }
    return;
}

void Routes::list_servers(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }
    if(!users_.is_allowed(id, "servers", "info")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    json j;
    j["servers"]=servers_.list_servers();

    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}

void Routes::list_users(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }
    if(!users_.is_allowed(id, "users", "info")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    json j;
    j["users"]=users_.list_users();

    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}