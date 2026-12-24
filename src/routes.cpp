#include "routes.hpp"
#include "utils.hpp"
#include <vector>
using namespace std;

Routes::Routes(const startup_config& config, Server_db& servers)
    : config_(config), servers_(servers) {
}

void Routes::send(struct mg_connection* c, struct mg_http_message* hm) {
    if (mg_match(hm->uri, mg_str("/health"), nullptr)) {
        health(c);
    } else {
        mg_http_reply(c, 404, "", "Not found\n");
    }
}

void Routes::health(struct mg_connection* c) {
    mg_http_reply(c, 200, "Content-Type: application/json\r\n", "{\"ok\":true}\n");
}