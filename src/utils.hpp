#pragma once
#include <string>
using namespace std;

struct startup_config{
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
bool add_server(string name, string path);
bool safe_write(string path, string data);

string get_unique_filename(string path);
int get_nr_files(string path);
string str_timestamp();
string rand_4_digit();