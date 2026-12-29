#include "routes.hpp"

void Routes::state_remove(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "states", "delete")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("state_id") || !body["state_id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if (states_.mp_.find(body["state_id"]) == states_.mp_.end()) {
        mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"unknown_state\"}\n");
        return;
    }
    states_.remove_live(body["state_id"]);
    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::state_add_access(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "states", "add")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("state_id") || !body["state_id"].is_string()
        || !body.contains("server_id") || !body["server_id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if (states_.mp_.find(body["state_id"]) == states_.mp_.end()) {
        mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"unknown_state\"}\n");
        return;
    }
    states_.add_access(body["state_id"], body["server_id"]);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::state_remove_access(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "states", "delete")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }
    if (!body.contains("state_id") || !body["state_id"].is_string()
        || !body.contains("server_id") || !body["server_id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if (states_.mp_.find(body["state_id"]) == states_.mp_.end()) {
        mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"unknown_state\"}\n");
        return;
    }
    states_.remove_access(body["state_id"], body["server_id"]);
    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::get_state_value(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id, 1);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }

    if (!body.contains("state_id") || !body["state_id"].is_string()
        || !body.contains("name") || !body["name"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if (states_.mp_.find(body["state_id"]) == states_.mp_.end()) {
        mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"unknown_state\"}\n");
        return;
    }
    if(!states_.has_access(body["state_id"], id)){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }
    if(body["name"]=="access_ids_milivps"){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden. Nice try.\"}\n");
        return;
    }

    if(!states_.mp_.at(body["state_id"]).contains(body["name"])){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    json j;
    j["value"]=states_.mp_.at(body["state_id"])[body["name"]];

    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}

void Routes::set_state_value(mg_connection* c, mg_http_message* hm){
    auto body_opt = get_body(c, hm);
    if(!body_opt) return;
    const json& body=*body_opt;

    if(!body.contains("id") || !body["id"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string id = body["id"];
    bool r= is_valid(c, hm, id, 1);
    if(!r){
        mg_http_reply(c, 401, "Content-Type: application/json\r\n","{\"error\":\"unauthorized\"}\n");
        return;
    }
    if (!body.contains("state_id") || !body["state_id"].is_string()
        || !body.contains("name") || !body["name"].is_string()||
        !body.contains("value")){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if (states_.mp_.find(body["state_id"]) == states_.mp_.end()) {
        mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"unknown_state\"}\n");
        return;
    }
    if(!states_.has_access(body["state_id"], id)){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }


    if(!states_.mp_.at(body["state_id"]).contains(body["name"])){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if(body["name"]=="access_ids_milivps"){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden. Nice try.\"}\n");
        return;
    }

    auto& current = states_.mp_.at(body["state_id"])[body["name"]];
    if(!(current.type()==body["value"].type()
        || (current.is_number_integer() && body["value"].is_number_integer()))){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    states_.mp_.at(body["state_id"])[body["name"]]=body["value"];
    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}