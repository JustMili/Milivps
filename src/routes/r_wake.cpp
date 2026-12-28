#include "routes.hpp"

void Routes::make_wake_config(mg_connection* c, mg_http_message* hm){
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
    if(!users_.is_allowed(id, "wake", "create")){
        mg_http_reply(c, 403, "Content-Type: application/json\r\n","{\"error\":\"Forbidden\"}\n");
        return;
    }

    if (!body.contains("acces")|| !body.contains("mac")){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }
    if(!is_array_of_strings(body["acces"])||!is_array_of_strings(body["mac"])){
        mg_http_reply(c, 400, "Content-Type: application/json\r\n","{\"error\":\"invalid_payload\"}\n");
        return;
    }

    wake_file out;
    out.acces=body["acces"];
    out.macs=body["macs"];
    wake_.make_wake(out);

    mg_http_reply(c, 201, "Content-Type: application/json\r\n","{\"status\":\"ok\"}\n");
    return;
}