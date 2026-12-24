#pragma once
#include "mongoose.h"
#include "utils.hpp"
#include "databases/db_primary.hpp"
#include <vector>
using namespace std;

//ou fuck i should have made classes for some the server database too...
//eh too late now, it's just messier not "wrong"
//nvm i am making clases for everything now
class Routes{
    public:
        Routes(const startup_config& config, Server_db& servers);
        void send(struct mg_connection* c, struct mg_http_message* hm);
    private:
        const startup_config& config_;
        Server_db& servers_;
        void health(struct mg_connection* c);
};