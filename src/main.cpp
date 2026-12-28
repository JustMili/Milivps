#include <iostream>
#include "mongoose.h"
#include "utils.hpp"
#include "auth.hpp"
#include <filesystem>
#include <vector>
//FUCK THE DEBUG FILES
#include "routes/routes.hpp"
#include "databases/db_primary.hpp"
#include "databases/names.hpp"
#include "art/art.hpp"
#include "databases/wake.hpp"
#include "databases/ram_states.hpp"

using namespace std;
const bool s_tls = false;

static void fn(struct mg_connection *c, int ev, void *ev_data) {
    if (ev == MG_EV_ACCEPT) {
        return;
    } else if (ev == MG_EV_HTTP_MSG) {
        auto *routes = static_cast<Routes *>(c->fn_data);
        if (!routes) {
            mg_http_reply(c, 500, "", "Routes not initialized\n");
            return;
        }
        auto *hm = static_cast<struct mg_http_message *>(ev_data);
        routes->send(c, hm);
    }
}


int main() {
    struct mg_mgr mgr;
    mg_mgr_init(&mgr);

    //FOR README: i think this works with tailscale too
    startup_config config;
    try{
        config= read_config("config.txt");
    }
    catch (const exception& e){
        cerr<<"Error while trying to read config from config.txt : "<< e.what()<<endl;
        cout<<"WARNING: Switching to default values. Good luck with that!"<<endl;
    }
    catch (...){
        cerr<<"Error while trying to read config from config.txt"<<endl;
        cout<<"WARNING: Switching to default values. Good luck with that!"<<endl;
    }
    //omg this whole time i overwritten by mistake the entire data_folder variable

    //README: https nah
    if(config.port==""){
        cout<<"INFO: Failed to read PORT from config. Switched to default value: 8087"<<endl;
        config.port="8087";
    }
    error_code ec;
    if(!filesystem::is_directory(config.data_folder)){
        cout<<"Info: directory \""<<config.data_folder<<"\" was not found. Making directory..."<<endl;
        if(filesystem::create_directories(config.data_folder, ec)){
            cout<<"Folder created"<<endl;
        }else if(!ec){
            cout<<"Folder already exists"<<endl;
        }else{
            cerr << "ERROR while creating folder: " << ec.message() <<endl;
            return 1;
        }
    }
    if(!make_basic_dirs(config.data_folder)){
        return 1;
    }

    //it's a bad system for names i knwo i know
    //but it was easy to code and it isn't too slow
    //and i am too lazy
    Name_db type_names(config.data_folder+"/names/types.txt", "vps\n");
    Name_db level_names(config.data_folder+"/names/levels.txt", "admin\nmanager\nview_action\n");
    Server_db servers(config.data_folder+"/servers", config.max_servers);
    servers.read_db();
    User_db users(config.data_folder+"/users", config.max_users);
    users.read_db();
    Wake_db wake(config.data_folder+"/wake");
    State_db states(config.data_folder+"/states");
    states.read_db();

    Routes router(config, servers, users, type_names, level_names, wake, states);
    string url_str = string("http://0.0.0.0:") + config.port;
    const char *url = url_str.c_str();
    if (mg_http_listen(&mgr, url, fn, &router) == nullptr) {
        mg_mgr_free(&mgr);
        cerr <<"Failed to start HTTPS listener on " <<url<<endl;
        return 1;
    }

    startup_title();
    startup_info();
    
    cout<<"HTTP server running on "<<url<<endl;
    //ENDL TO FORCE DISPLAY OUTPUT
    
    for (;;) {
        mg_mgr_poll(&mgr, 1000);
    }

    //End clean
    mg_mgr_free(&mgr);
    return 0;
}