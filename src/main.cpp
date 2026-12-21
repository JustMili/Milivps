#include <iostream>
#include "mongoose.h"
#include "utils.hpp"
#include <filesystem>

using namespace std;
const bool s_tls = false;
static struct mg_str s_cert;
static struct mg_str s_key;

static void fn(struct mg_connection *c, int ev, void *ev_data) {
    if (ev == MG_EV_ACCEPT) {
        return;
        //if (!s_tls) return;
        //Init TLS
        //struct mg_tls_opts opts = {};
        //opts.cert = s_cert;
        //opts.key = s_key;
        //mg_tls_init(c, &opts);
    } else if (ev == MG_EV_HTTP_MSG) {
        struct mg_http_message *hm = (struct mg_http_message *) ev_data;
        if (mg_match(hm->uri, mg_str("/health"), nullptr)) {
            mg_http_reply(c, 200, "Content-Type: application/json\r\n", "{\"ok\":true}\n");
        } else {
            mg_http_reply(c, 404, "", "Not found\n");
        }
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
        return 1;
    }
    catch (...){
        cerr<<"Error while trying to read config from config.txt"<<endl;
        return 1;
    }
    //cout<<config.cert_path<<endl<<config.key_path<<endl<<config.port<<endl;

    //README: https nah
    /*
    if(config.cert_path=="" && s_tls){
        cerr<<"Failed to read CERT_PATH from config"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }
    if(config.key_path=="" && s_tls){
        cerr<<"Failed to read KEY_PATH from config"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }
    if(config.port=="" && s_tls){
        cerr<<"Failed to read PORT from config"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }

    const char *cert_p;
    const char *key_p;
    if (s_tls) {
        cert_p = config.cert_path.c_str();
        key_p = config.key_path.c_str();
        s_cert = mg_file_read(&mg_fs_posix, cert_p);
        s_key = mg_file_read(&mg_fs_posix, key_p);
    }

    if(s_tls && s_cert.buf == nullptr){
        cerr<<"Failed to read "<<cert_p<<" file"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }

    if(s_tls && s_key.buf == nullptr){
        cerr<<"Failed to read "<<key_p<<" file"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }*/
    if(config.port==""){
        cout<<"INFO: Failed to read PORT from config. Switched to default value: 8087"<<endl;
        config.port="8087";
        //mg_mgr_free(&mgr);
        //mg_free(s_cert.buf);
        //mg_free(s_key.buf);
        //return 1;
    }
    error_code ec;
    if(!filesystem::is_directory(config.data_folder)){
        cout<<"Info: directory \""<<config.data_folder<<"\" was not found. Making directory..."<<endl;
        if(filesystem::create_directories(config.data_folder, ec)){
            cout<<"Folder created"<<endl;
        }else if(!ec){
            cout<<"Folder already exists"<<endl;
        }else{
            cerr << "Error creating folder: " << ec.message() <<endl;
            return 1;
        }
    }
    if(!make_basic_dirs(config.data_folder)){
        return 1;
    }
    //const char *url = s_tls ? "https://0.0.0.0:8443" : "http://0.0.0.0:8080";
    string url_str = string("http://0.0.0.0:") + config.port;
    const char *url = url_str.c_str();
    if (mg_http_listen(&mgr, url, fn, nullptr) == nullptr) {
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        cerr <<"Failed to start HTTPS listener on " <<url<<endl;
        return 1;
    }
    
    cout<<"Http/s server running on "<<url<<endl;
    //ENDL TO FORCE DISPLAY OUTPUT
    
    for (;;) {
        mg_mgr_poll(&mgr, 1000);
    }

    //End clean
    mg_mgr_free(&mgr);
    mg_free(s_cert.buf);
    mg_free(s_key.buf);
    return 0;
}