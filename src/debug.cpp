#include <iostream>
#include "utils.hpp"
#include <string>
using namespace std;

void debug_servers_id(vector<server>&v){
    for(size_t i=0; i<v.size(); i++){
        cout<<v[i].id<<endl;
    }
    return;
}

void debug_add_test_servers(vector<server>&v, int nr, string path){
    for(int i =0; i<nr; i++){
        add_server_live("test"+to_string(i), path, v);
    }
    return;
}