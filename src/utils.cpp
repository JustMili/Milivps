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

#ifdef _WIN32
#include <io.h>
#define SYNC_FILE(f) _commit(_fileno(f))
#else
#include <unistd.h>
#define SYNC_FILE(f) fsync(fileno(f))
#endif
using namespace std;
using namespace std::filesystem;
using namespace std::chrono;

startup_config read_config(std::string config_path){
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

bool read_servers_registr(vector<server>&v ,string path){
    for (const auto& entry : directory_iterator(path)) {
        if (entry.is_regular_file()) {
            data_read file_c = universal_reader(entry.path().string());
            server temp;
            for(size_t i =0; i<file_c.names.size(); i++){
                if(file_c.names[i] == "id"){
                    temp.id=file_c.values[i];
                }else if(file_c.names[i]=="auth"){
                    temp.auth=file_c.values[i];
                }
            }
            v.push_back(temp);
        }
    }
    sort(v.begin(), v.end(), server_comp);
    return 1;
}

bool add_server_live(string name, string path, vector<server>&v){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path));
    string unique_file = path+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp;
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return 0;
    }
    server temp;
    temp.id = unr+rn+timestamp;
    temp.auth=auth_token;
    v.push_back(temp);
    sort(v.begin(), v.end(), server_comp);
    return 1;
}

bool server_comp(const server& a, const server& b){
    return a.id<b.id;
}

int get_server(string id, vector<server>&v){
    auto it = lower_bound(v.begin(), v.end(), id, comp_search_id);
    if (it == v.end() || it->id != id){
        return -1;
    }
    return static_cast<int>(it - v.begin());
}

bool comp_search_id(const server& a, const string&id){
    return a.id<id;
}

bool make_basic_dirs(string root_p){
    error_code ecc;
    create_directories(root_p+"/servers", ecc);
    if(ecc){cerr<<"Error creating folder: "<<root_p+"/servers"<<endl; return 0;}
    return 1;
}

bool add_server(string name, string path){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path));
    string unique_file = path+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp;
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return 0;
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

    FILE* f = std::fopen(tmp.c_str(), "wb");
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