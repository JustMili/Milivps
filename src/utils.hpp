#pragma once
#include <string>
using namespace std;

struct startup_config{
    string cert_path;
    string key_path;
    string port;
    string data_folder="data_folder";
};

struct name_data_content {
    string name;
    string data;
};

int get_set_char(string str);
int get_first_nonspace(string str);
int get_last_nonspace(string str);
string strto_lower(string str);
name_data_content get_config_val_str(string str);

startup_config read_config(string config_path);

bool make_basic_dirs(string root_p);
bool add_server(string name, string auth_token, string unique_file);