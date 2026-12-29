#include <vector>
#include <string>
#include "utils.hpp"
#include "auth.hpp"
#include "db_primary.hpp"
#include <iostream>
#include <algorithm>
#include <filesystem>
#include <charconv>
#include <fstream>
using namespace std::filesystem;
using namespace std;

User_db::User_db(string p, size_t max){
    path_=p;
    max_=max;
}

bool User_db::user_comp(const user_refr& a, const user_refr& b){
    return a.id<b.id;
}

void User_db::_sort_yourself(){
    sort(users_.begin(), users_.end(), user_comp);
    return;
}

void User_db::add_user(string name, int level){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path_));
    string unique_file = path_+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp+"\n"+"LEVEL="+to_string(level);
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return;
    }
    return;
}

void User_db::add_user_live(string name, int level){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path_));
    string unique_file = path_+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp+"\n"+"LEVEL="+to_string(level);
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return;
    }
    user_refr temp;
    user_info temp2;
    temp.id = unr+rn+timestamp;
    temp2.auth=auth_token;
    temp2.level=level;
    usr_data_.push_back(temp2);
    temp.extended_i=usr_data_.size()-1;
    users_.push_back(temp);
    _sort_yourself();
    return;
}

bool User_db::is_allowed(string id,string group, string action){
    //if(id=="DEBUG"){return 1;}
    int i = get_user(id);
    if(i==-1){
        return 0;
    }
    int level = usr_data_[users_[i].extended_i].level;
    if(level==0){return 1;}
    if(group=="users"){
        if(level == 1 || level == 2){return 0;}
    }
    if(action=="delete" && level==2){return 0;}
    return 1;
}

void User_db::read_db(){
    int itt = 0;
    for (const auto& entry : directory_iterator(path_)) {
        if(!(static_cast<size_t>(itt)<max_)){break;}
        if (entry.is_regular_file()) {
            data_read file_c = universal_reader(entry.path().string());
            user_refr temp;
            user_info temp2;
            for(size_t i =0; i<file_c.names.size(); i++){
                if(file_c.names[i] == "id"){
                    temp.id=file_c.values[i];
                }else if(file_c.names[i]=="auth"){
                    temp2.auth=file_c.values[i];
                }else if(file_c.names[i]=="level"){
                    temp2.level=stoi(file_c.values[i]);
                }
            }
            usr_data_.push_back(temp2);
            temp.extended_i=usr_data_.size()-1;
            users_.push_back(temp);
            itt++;
        }
    }
    _sort_yourself();
    return;
}

void User_db::read_one(string id){
    data_read file_c = universal_reader(path_+"/"+id);
    user_refr temp;
    user_info temp2;
    for(size_t i =0; i<file_c.names.size(); i++){
        if(file_c.names[i] == "id"){
            temp.id=file_c.values[i];
        }else if(file_c.names[i]=="auth"){
            temp2.auth=file_c.values[i];
        }else if(file_c.names[i]=="level"){
            temp2.level=stoi(file_c.values[i]);
        }
    }
    temp.id=id;
    usr_data_.push_back(temp2);
    temp.extended_i=usr_data_.size()-1;
    users_.push_back(temp);
    _sort_yourself();
    return;
}

bool User_db::user_id_comp(const user_refr& a, const string&id){
    return a.id<id;
}

bool User_db::min_comp(user_refr&a, user_refr&b){
    return a.last_tick<b.last_tick;
}

int User_db::get_min_called(){
    auto it = min_element(users_.begin(), users_.end(), min_comp);
    int index = distance(users_.begin(), it);
    return index;
}

void User_db::replace(string id, int i_small, int i_big){
    if(i_small==-1|| i_big == -1){
        cerr<<"ERROR: invalid index at replace"<<endl;
        return;
    }
    user_refr temp;
    user_info temp2;
    data_read file_c = universal_reader(path_+"/"+id);
    for(size_t i =0; i<file_c.names.size(); i++){
        if(file_c.names[i] == "id"){
            temp.id=file_c.values[i];
        }else if(file_c.names[i]=="auth"){
            temp2.auth=file_c.values[i];
        }else if(file_c.names[i]=="level"){
            temp2.level=stoi(file_c.values[i]);
        }
    }
    temp.id=id;
    usr_data_[i_big]=temp2;
    temp.extended_i=i_big;
    users_[i_small]=temp;
    _sort_yourself();
    return;
}

int User_db::get_user(string id){
    if(!safe_id(id)) return -1;
    //this function is meant to be used after read functions are called
    if(users_.empty()){
        return -1;
    }
    auto it = lower_bound(users_.begin(), users_.end(), id, user_id_comp);
    if (it == users_.end() || it->id != id){
        //return -1;
        ifstream file(path_+"/"+id);
        if(!file){
            return -1;
        }
        file.close();
        if(users_.size()>= max_ ){
            int s = get_min_called();
            int b = users_[s].extended_i;
            replace(id, s, b);
            return get_user(id);
        }else{
            read_one(id);
            return get_user(id);
        }
    }
    int rsp = static_cast<int>(it - users_.begin());
    tick_++;
    users_[rsp].last_tick=tick_;
    return rsp;
}

void User_db::delete_user(string id){
    if(!safe_id(id)) return;
    try{
        if(!filesystem::remove(path_+"/"+id)){
            cerr<<"WARNING: delete_user wass called on id: "<<id<<" but user file didn't exist."<<endl;
        }
    }catch (const filesystem::filesystem_error& err) {
        std::cerr << "ERROR at action delete_user id: "<<id<<" error: " << err.what() << endl;
    }
    int index = get_user(id);
    if(index==-1){
        return;
    }
    int i2 = users_[index].extended_i;
    users_.erase(users_.begin()+index);
    usr_data_.erase(usr_data_.begin()+i2);
    for (auto& u :users_) {
        if (u.extended_i > i2) {
            u.extended_i--;
        }
    }
    return;
}

void User_db::debug_vector_size(){
    cout<<users_.size()<<endl;
    return;
}

bool User_db::is_valid(string id, string auth){
    //if(id=="DEBUG"){return 1;}
    int idx= get_user(id);
    if(idx == -1){
        return 0;
    }
    if(usr_data_[users_[idx].extended_i].auth == auth && auth!=""){
        return 1;
    }
    return 0;
}

vector<string> User_db::list_users(){
    vector<string> res;
    for (const auto& entry : directory_iterator(path_)) {
        if (entry.is_regular_file()) {
            res.push_back(entry.path().filename().string());
        }
    }

    return res;
}

//Servers:

Server_db::Server_db(string p, size_t max){
    path_=p;
    max_=max;
}

void Server_db::add_server(string name, int type){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path_));
    string unique_file = path_+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp+"\n"+"LAST_TIMESTAMP=-1"
    +"\n"+"TYPE="+to_string(type);
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return;
    }
    return;
}

void Server_db::add_server_live(string name, int type){
    string auth_token=make_auth_key();
    string unr = to_string(get_unique_filename_nr(path_));
    string unique_file = path_+"/"+unr;
    string rn = rand_4_digit();
    string timestamp = str_timestamp();
    string content = "NAME="+name+"\n"+"AUTH="+auth_token+"\n"+"TIMESTAMP="+timestamp+"\n"+"ID="+unr+rn+timestamp+"\n"+"LAST_TIMESTAMP=-1"
    +"\n"+"TYPE="+to_string(type);
    if(!safe_write(unique_file+rn+timestamp, content)){
        cerr<<"Error safe write"<<endl;
        return;
    }
    server temp;
    server_info temp2;
    temp.id = unr+rn+timestamp;
    temp2.auth=auth_token;
    sv_data_.push_back(temp2);
    temp.extended_i=sv_data_.size()-1;
    servers_.push_back(temp);
    _sort_yourself();
    return;
}

bool Server_db::server_comp(const server& a, const server& b){
    return a.id<b.id;
}

void Server_db::_sort_yourself(){
    sort(servers_.begin(), servers_.end(), server_comp);
    return;
}

void Server_db::read_db(){
    int itt =0;
    for (const auto& entry : directory_iterator(path_)) {
        if(!(static_cast<size_t>(itt)<max_)){break;}
        if (entry.is_regular_file()) {
            data_read file_c = universal_reader(entry.path().string());
            server temp;
            server_info temp2;
            for(size_t i =0; i<file_c.names.size(); i++){
                if(file_c.names[i] == "id"){
                    temp.id=file_c.values[i];
                }else if(file_c.names[i]=="auth"){
                    temp2.auth=file_c.values[i];
                }else if(file_c.names[i]=="last_timestamp"){
                    auto [ptr, ec] =from_chars(file_c.values[i].data(), file_c.values[i].data()+file_c.values[i].size(), temp2.last_ping);
                    if(!(ec == std::errc() && ptr == file_c.values[i].data()+file_c.values[i].size())){
                        cout<<"WARNING: invalid last_timestamp. switched to default value:-1"<<endl;
                        temp2.last_ping=-1;
                    }
                }else if(file_c.names[i]=="type"){
                    temp2.type=stoi(file_c.values[i]);
                }
            }
            sv_data_.push_back(temp2);
            temp.extended_i=sv_data_.size()-1;
            servers_.push_back(temp);
            itt++;
        }
    }
    _sort_yourself();
    return;
}

bool Server_db::comp_search_id(const server& a, const string&id){
    return a.id<id;
}

bool Server_db::min_comp(server&a, server&b){
    return a.last_tick<b.last_tick;
}

int Server_db::get_min_called(){
    auto it = min_element(servers_.begin(), servers_.end(), min_comp);
    int index = distance(servers_.begin(), it);
    return index;
}

void Server_db::replace(string id, int i_small, int i_big){
    if(i_small==-1|| i_big == -1){
        cerr<<"ERROR: invalid index at replace"<<endl;
        return;
    }
    server temp;
    server_info temp2;
    data_read file_c = universal_reader(path_+"/"+id);
    for(size_t i =0; i<file_c.names.size(); i++){
        if(file_c.names[i] == "id"){
            temp.id=file_c.values[i];
        }else if(file_c.names[i]=="auth"){
            temp2.auth=file_c.values[i];
        }else if(file_c.names[i]=="type"){
            temp2.type=stoi(file_c.values[i]);
        }else if(file_c.names[i]=="last_timestamp"){
            auto [ptr, ec] =from_chars(file_c.values[i].data(), file_c.values[i].data()+file_c.values[i].size(), temp2.last_ping);
            if(!(ec == std::errc() && ptr == file_c.values[i].data()+file_c.values[i].size())){
                cout<<"WARNING: invalid last_timestamp. switched to default value:-1"<<endl;
                temp2.last_ping=-1;
            }
        }
    }
    temp.id=id;
    sv_data_[i_big]=temp2;
    temp.extended_i=i_big;
    servers_[i_small]=temp;
    _sort_yourself();
    return;
}

void Server_db::read_one(string id){
    data_read file_c = universal_reader(path_+"/"+id);
    server temp;
    server_info temp2;
    for(size_t i =0; i<file_c.names.size(); i++){
        if(file_c.names[i] == "id"){
            temp.id=file_c.values[i];
        }else if(file_c.names[i]=="auth"){
            temp2.auth=file_c.values[i];
        }else if(file_c.names[i]=="type"){
            temp2.type=stoi(file_c.values[i]);
        }else if(file_c.names[i]=="last_timestamp"){
            auto [ptr, ec] =from_chars(file_c.values[i].data(), file_c.values[i].data()+file_c.values[i].size(), temp2.last_ping);
            if(!(ec == std::errc() && ptr == file_c.values[i].data()+file_c.values[i].size())){
                cout<<"WARNING: invalid last_timestamp. switched to default value:-1"<<endl;
                temp2.last_ping=-1;
            }
        }
    }
    temp.id = id;
    sv_data_.push_back(temp2);
    temp.extended_i=sv_data_.size()-1;
    servers_.push_back(temp);
    _sort_yourself();
    return;
}

int Server_db::get_server(string id){
    if(!safe_id(id)) return -1;
    //this function is meant to be used after read functions are called
    if(servers_.empty()){
        return -1;
    }
    auto it = lower_bound(servers_.begin(), servers_.end(), id, comp_search_id);
    if (it == servers_.end() || it->id != id){
        //return -1;
        ifstream file(path_+"/"+id);
        if(!file){
            return -1;
        }
        file.close();
        if(servers_.size()>= max_ ){
            int s = get_min_called();
            int b = servers_[s].extended_i;
            replace(id, s, b);
            return get_server(id);
        }else{
            read_one(id);
            return get_server(id);
        }
    }
    int rsp = static_cast<int>(it - servers_.begin());
    tick_++;
    servers_[rsp].last_tick=tick_;
    return rsp;
}

void Server_db::debug_vector_size(){
    cout<<servers_.size()<<endl;
    return;
}

int64_t Server_db::get_timestamp(string id){//MAKE SURE ID EXISTS
    int idx = get_server(id);
    if(idx==-1){
        return -1;
    }
    return sv_data_[servers_[idx].extended_i].last_ping;
}

bool Server_db::is_valid(string id, string auth){
    //if(auth =="DEBUG"){return 1;}
    int idx= get_server(id);
    if(idx == -1){
        return 0;
    }
    if(sv_data_[servers_[idx].extended_i].auth == auth && auth!=""){
        return 1;
    }
    return 0;
}

void Server_db::delete_server(string id){
    if(!safe_id(id)) return;
    try{
        if(!filesystem::remove(path_+"/"+id)){
            cerr<<"WARNING: delete_server wass called on id: "<<id<<" but server file didn't exist."<<endl;
        }
    }catch (const filesystem::filesystem_error& err) {
        std::cerr << "ERROR at action delete_server id: "<<id<<" error: " << err.what() << endl;
    }
    int index = get_server(id);
    if(index==-1){
        return;
    }
    int i2 = servers_[index].extended_i;
    servers_.erase(servers_.begin()+index);
    sv_data_.erase(sv_data_.begin()+i2);
    for (auto& u :servers_) {
        if (u.extended_i > i2) {
            u.extended_i--;
        }
    }
    return;
}

void Server_db::update_timestamp(string id){
    int i = get_server(id);
    if(i == -1){
        return;
    }
    int64_t now = get_timestamp_seconds();
    size_t data_idx = servers_[i].extended_i;
    sv_data_[data_idx].last_ping = now;

    ifstream file(path_ + "/" + id);
    if(!file){return;}

    string line;
    string c;
    while(getline(file, line)){
        if(strto_lower(line).find("last_timestamp") !=string::npos){
            c += "LAST_TIMESTAMP=" + to_string(now) + "\n";
        }else{
            c += line + "\n";
        }
    }
    file.close();
    safe_write(path_ + "/" + id, c);
}

bool Server_db::is_online(string id){
    uint64_t now = get_timestamp_seconds();
    int i = get_server(id);
    if(i==-1){return false;}
    if (now < sv_data_[servers_[i].extended_i].last_ping) {
        return false;
    }
    return !((now)-sv_data_[servers_[i].extended_i].last_ping>=60);
}

vector<string> Server_db::list_servers(){
    vector<string> res;
    for (const auto& entry : directory_iterator(path_)) {
        if (entry.is_regular_file()) {
            res.push_back(entry.path().filename().string());
        }
    }

    return res;
}