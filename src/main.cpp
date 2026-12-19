#include <iostream>
#include "mongoose.h"

using namespace std;
static struct mg_str s_cert;
static struct mg_str s_key;

static void fn(struct mg_connection *c, int ev, void *ev_data) {
    if (ev == MG_EV_ACCEPT) {
        //Init TLS
        struct mg_tls_opts opts = {};
        opts.cert = s_cert;
        opts.key = s_key;
        mg_tls_init(c, &opts);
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

    const char *cert_p = "certs/cert.pem";
    const char *key_p = "certs/key.pem";
    s_cert = mg_file_read(&mg_fs_posix, cert_p);
    s_key = mg_file_read(&mg_fs_posix, key_p);

    if(s_cert.buf == nullptr){
        cerr<<"Failed to read "<<cert_p<<" file"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }

    if(s_key.buf == nullptr){
        cerr<<"Failed to read "<<key_p<<" file"<<endl;
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        return 1;
    }

    const char *url = "https://0.0.0.0:8443";
    if (mg_http_listen(&mgr, url, fn, nullptr) == nullptr) {
        mg_mgr_free(&mgr);
        mg_free(s_cert.buf);
        mg_free(s_key.buf);
        cerr <<"Failed to start HTTPS listener on " <<url<<endl;
        return 1;
    }
    
    cout<<"Https server running on "<<url<<endl;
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