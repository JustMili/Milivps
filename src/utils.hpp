#pragma once
#include <string>
#include <vector>
using namespace std;

struct startup_config{
    string port;
    string data_folder="data_folder";
};

struct name_data_content {
    string name;
    string data;
};

struct data_read {
    vector<string> names;
    vector<string> values;
};

struct server{
    string id;
    string auth;
};

int get_set_char(string str);
int get_first_nonspace(string str);
int get_last_nonspace(string str);
string strto_lower(string str);
name_data_content get_config_val_str(string str);

startup_config read_config(string config_path);

bool make_basic_dirs(string root_p);
bool add_server(string name, string path);
bool safe_write(string path, string data);

int get_unique_filename_nr(string path);
int get_nr_files(string path);
string str_timestamp();
string rand_4_digit();

data_read universal_reader(string path);
bool read_servers_registr(vector<server>&v ,string path);
bool server_comp(const server& a, const server& b);
bool add_server_live(string name, string path, vector<server>&v);
int get_server(string id, vector<server>&v);
bool comp_search_id(const server& a, const string&id);