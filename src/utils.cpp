#include "utils.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <exception>
#include <cstring>
#include <cctype>
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include "auth.hpp"
#include <chrono>
#include <random>
#include <sstream>
#include <iomanip>
#include <vector>
#include <charconv>
#include "json.hpp"

#ifdef _WIN32
#include <io.h>
#define SYNC_FILE(f) _commit(_fileno(f))
#else
#include <unistd.h>
#define SYNC_FILE(f) fsync(fileno(f))
#endif
using namespace std;
using namespace filesystem;
using namespace chrono;
using json = nlohmann::json;

startup_config read_config(string config_path){
    ifstream file(config_path);

    if(!file){
        throw runtime_error("Can't open the file.");
    }
    string line;
    startup_config out;
    /*IMPORTANT NOTE TO ADD TO README: THE CONFIG READ OVERWRITES VARIABLES
    WITH LAST DECLARATION FOUND TILL THE END OF THE FILE
    (ALSO IGNORES VARIABLES THAT ARE NOT NEEDED)
    */
    while (getline(file, line))
    {
        name_data_content line_data = get_config_val_str(line);
        line_data.name=strto_lower(line_data.name);//FOR README: CAN BE LOWERCASE
        if(line_data.name=="data_dir"){
            out.data_folder=line_data.data;
        }
        else if(line_data.name=="port"){
            out.port=line_data.data;
        }else if(line_data.name=="max_ram_users"){
            size_t r=0;
            auto [ptr, ec] = from_chars(line_data.data.data(), line_data.data.data() + line_data.data.size(), r);
            if (ec == errc() && ptr == line_data.data.data() + line_data.data.size()) {
                out.max_users=r;
            }
        }else if(line_data.name=="max_ram_servers"){
            size_t r=0;
            auto [ptr, ec] = from_chars(line_data.data.data(), line_data.data.data() + line_data.data.size(), r);
            if (ec == errc() && ptr == line_data.data.data() + line_data.data.size()) {
                out.max_servers=r;
            }
        }
    }
    return out;
}

data_read universal_reader(string path){
    data_read out;
    ifstream file(path);

    if(!file){
        throw runtime_error("Can't open the file.");
    }
    string line;

    while ((getline(file, line)))
    {
        name_data_content line_data = get_config_val_str(line);
        line_data.name=strto_lower(line_data.name);//FOR README: CAN BE LOWERCASE
        out.names.push_back(line_data.name);
        out.values.push_back(line_data.data);
    }
    return out;
}


bool make_basic_dirs(string root_p){
    error_code ecc;
    vector<string> onetime = {"servers", "users", "names", "wake", "states"};
    for(size_t i=0; i<onetime.size(); i++){
        create_directories(root_p+"/"+onetime[i], ecc);
        if(ecc){cerr<<"Error creating folder: "<<root_p+"/servers"<<endl; return 0;}
    }
    return 1;
}

string str_timestamp(){
    auto now = system_clock::now();
    auto ms = duration_cast<microseconds>(now.time_since_epoch()).count();
    string timestamp = to_string(ms);
    return timestamp;
}

bool safe_write(string path, string data) {
    string tmp = path;
    tmp += ".tmp";

    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return 0;

    if (fwrite(data.data(), 1, data.size(), f) != data.size() || fflush(f) != 0 || SYNC_FILE(f) != 0) {
        fclose(f);
        remove(tmp);
        return 0;
    }
    fclose(f);

    error_code ec;
    rename(tmp, path, ec);
    if (ec) {
        remove(tmp, ec);
        return 0;
    }
    return 1;
}

int get_unique_filename_nr(string path){
    int list_c = get_nr_files(path);
    int adder =0;
    string res = path;
    while (exists(path+"/"+to_string(list_c+adder)))
    {
        adder++;
    }
    return list_c+adder;
}

int get_nr_files(string path){
    int count=0;
    for (const auto& entry : directory_iterator(path)) {
        if (entry.is_regular_file()) {
            count++;
        }
    }
    return count;
}

int get_set_char(string str){
    int r =0;
    for(size_t i =0; i<str.length(); i++){
        if(str[i]==':' || str[i]=='='){
            r=i;break;
        }
    }
    return r;
}

int get_first_nonspace(string str){
    int r = 0;
    for(size_t i = 0; i<str.length(); i++){
        if(str[i]!=' '){
            r =i;
            break;
        }
    }
    return r;
}

int get_last_nonspace(string str){
    if(str.empty()){
        return 0;
    }
    int r = 0;
    bool dif = true;
    if(str[str.length()-1]!=' '){
        return str.length();
    }
    for(size_t i = 0; i<str.length(); i++){
        if(str[i]==' '&&dif){
            r =i;
            dif = false;
        }else if(str[i]!=' '){
            dif=true;
        }
    }
    return r;
}

name_data_content get_config_val_str(string str){
    name_data_content out;
    string name_sep1 = str.substr(0, get_set_char(str));
    string name_sep2 = name_sep1.substr(get_first_nonspace(name_sep1));
    out.name = name_sep2.substr(0, get_last_nonspace(name_sep2));
    string sep1 = str.substr(get_set_char(str) + 1);
    string sep2 = sep1.substr(get_first_nonspace(sep1));
    out.data = sep2.substr(0, get_last_nonspace(sep2));
    return out;
}

string strto_lower(string str){
    transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return tolower(c);
    });
    return str;
}

string rand_4_digit(){
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dist(0, 9999);
    ostringstream oss;
    oss << setw(4) << setfill('0') << dist(gen);
    string res = oss.str();
    return res;
}

string_view trim_sv(string_view sv) {//REMEMBER JUST FOR NO MEMORY CHECKS
    constexpr string_view ws = " \t\r\n";
    sv.remove_prefix(min(sv.size(), sv.find_first_not_of(ws)));
    sv.remove_suffix(sv.size() - min(sv.size(), sv.find_last_not_of(ws) + 1));
    return sv;
}

string trim(const string& s) {
    const string ws = " \t\r\n";
    const auto first = s.find_first_not_of(ws);
    if (first == string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}


uint64_t get_timestamp_seconds() {
    const auto now = chrono::system_clock::now();
    const auto epoch = now.time_since_epoch();
    const auto seconds = chrono::duration_cast<chrono::seconds>(epoch);
    return static_cast<uint64_t>(seconds.count());
}

string new_name(string path){
    string timestamp = str_timestamp();
    string rn = rand_4_digit();
    string unr = to_string(get_unique_filename_nr(path));
    string unique_file = path+"/"+unr;
    string res = unique_file+rn+timestamp;
    return res;
}

bool is_valid_mac(string_view mac) {
    if (mac.size() == 17) {
        char sep = mac[2];
        if (sep != ':' && sep != '-') return false;

        for (size_t i = 0; i < 17; ++i) {
            if (i % 3 == 2) {
                if (mac[i] != sep) return false;
            } else {
                if (!isxdigit(static_cast<unsigned char>(mac[i]))) return false;
            }
        }
        return true;
    }

    if (mac.size() == 14) {
        for (size_t i = 0; i < 14; ++i) {
            if (i == 4 || i == 9) {
                if (mac[i] != '.') return false;
            } else {
                if (!isxdigit(static_cast<unsigned char>(mac[i]))) return false;
            }
        }
        return true;
    }

    return false;
}

string normalize_mac(const string& mac, bool uppercase) {
    string clean;
    clean.reserve(12);

    for (unsigned char c : mac) {
        if (c == ':' || c == '-' || c == '.') {
            continue;
        }
        clean.push_back(uppercase ? toupper(c) : tolower(c));
    }


    string normalized;
    normalized.reserve(17);
    for (size_t i = 0; i < 12; i += 2) {
        if (i > 0) normalized.push_back(':');
        normalized.push_back(clean[i]);
        normalized.push_back(clean[i + 1]);
    }

    return normalized;
}

bool is_array_of_strings(const json& j) {
    return j.is_array() && all_of(j.begin(), j.end(), [](const json& elem) {
        return elem.is_string();
    });
}

optional<int> can_be_int(string_view str) {
    int value = 0;
    auto [ptr, ec] = from_chars(str.data(), str.data() + str.size(), value);

    if (ec == errc() && ptr == str.data() + str.size()) {
        return value;
    }
    return nullopt;
}

optional<bool> can_be_bool(string_view str) {
    //FOR README: CAN BE LOWER/UPPER CASE
    //FOR ME: DON'T FORGET TO LOWERCASE
    if (str == "1" || str == "true") {
        return true;
    }
    if (str == "0" || str=="false") {
        return false;
    }
    return nullopt;
}

bool safe_id(const string& id){
    return !id.empty() && id!="." && id!=".." && id.find_first_of("/\\")==string::npos;
}