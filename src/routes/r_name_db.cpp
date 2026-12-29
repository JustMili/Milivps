#include "routes.hpp"

void Routes::set_name(mg_connection* c, mg_http_message* hm){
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
    //FOR README: "name" means server type or user level;
    if (!body.contains("name") || !body["name"].is_string()
    || !body.contains("number") || !body["number"].is_number_integer()||
    body["number"]<0 || !body.contains("value")|| !body["value"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if(!users_.is_allowed(id, "names", "set")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    string name=body["name"];
    int index = body["number"];
    string value = body["value"];

    if(name=="server_type"){
        type_names_.set_name(index, value);
    }else if(name=="user_type"){
        level_names_.set_name(index, value);
    }else{
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::delete_name(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "names", "delete")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("name") || !body["name"].is_string()
    || !body.contains("number") || !body["number"].is_number_integer()||
    body["number"]<0){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string name=body["name"];
    int index = body["number"];
    if(name=="server_type"){
        type_names_.delete_name(index);
    }else if(name=="user_type"){
        level_names_.delete_name(index);
    }else{
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}

void Routes::get_names_size(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "names", "info")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }
    
    if (!body.contains("name") || !body["name"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string name=body["name"];
    size_t rsp;
    if(name=="server_type"){
        rsp=type_names_.size_names();
    }else if(name=="user_type"){
        rsp=level_names_.size_names();
    }else{
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    json j = {
        {"size", rsp}
    };
    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}

void Routes::get_name_list(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "names", "get")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("name") || !body["name"].is_string()){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    json j;
    string name = body["name"];
    if(name=="server_type"){
        j["names"]=type_names_.get_names();
    }else if(name=="user_type"){
        j["names"]=level_names_.get_names();
    }else{
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}

void Routes::get_name(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "names", "get")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("name") || !body["name"].is_string()
    || !body.contains("number") || !body["number"].is_number_integer()||
    body["number"]<0){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string name=body["name"];
    int index = body["number"];
    json j;
    if(name=="server_type"){
        j["value"]=type_names_.get_type_name(index);
    }else if(name=="user_type"){
        j["value"]=level_names_.get_type_name(index);
    }else{
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    string json_rsp = j.dump();
    mg_http_reply(c, 201, "Content-Type: application/json\r\n", "%s\n", json_rsp.c_str());
    return;
}