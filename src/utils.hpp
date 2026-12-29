#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

struct startup_config{
    string port;
    string data_folder="data_folder";
    size_t max_users=250;
    size_t max_servers=2000;
};

struct name_data_content {
    string name;
    string data;
};

struct data_read {
    vector<string> names;
    vector<string> values;
};


int get_set_char(string str);
int get_first_nonspace(string str);
int get_last_nonspace(string str);
string strto_lower(string str);
name_data_content get_config_val_str(string str);

startup_config read_config(string config_path);

bool make_basic_dirs(string root_p);
bool safe_write(string path, string data);

int get_unique_filename_nr(string path);
int get_nr_files(string path);
string str_timestamp();
string rand_4_digit();

data_read universal_reader(string path);

string_view trim_sv(string_view sv);
string trim(const std::string& s);
uint64_t get_timestamp_seconds();

string new_name(string path);
bool is_valid_mac(string_view mac);
string normalize_mac(const string& mac, bool uppercase = false);
bool is_array_of_strings(const json& j);
optional<int> can_be_int(string_view str);
optional<bool> can_be_bool(string_view str);
bool safe_id(const string& id);