#include "wake.hpp"
#include "utils.hpp"
#include <fstream>
#include <string>
#include <filesystem>

Wake_db::Wake_db(string path){
    path_=path;
    return;
}

optional<wake_file> Wake_db::read_wake(string wake_id){
    if(!safe_id(wake_id)) return nullopt;
    wake_file out;
    ifstream f(path_+"/"+wake_id);
    if(!f){
        cerr<<"ERROR: no wake file found. wake_id: "<<wake_id<<endl;
        return nullopt;
    }

    string line;
    int switcher=0;
    while (getline(f, line))
    {
        line=trim(line);
        line=strto_lower(line);
        if(line == "[access]"){
            switcher=1;
            continue;
        }else if(line=="[macaddr]"){
            switcher=2;
            continue;
        }
        if(switcher==1&&line !=""){
            out.access.push_back(line);
        }else if(switcher== 2 && line !=""){
            if(is_valid_mac(line)){
                out.macs.push_back(line);
            }
        }
    }
    
    return out;
}

void Wake_db::update_file(string wake_id, wake_file input){
    string tow="";
    tow+="[access]\n";
    for(size_t i=0; i<input.access.size(); i++){
        tow+=input.access[i]+"\n";
    }
    tow+="[macaddr]\n";
    for(size_t i=0; i<input.macs.size(); i++){
        if(is_valid_mac(input.macs[i])){
            tow+=normalize_mac(input.macs[i])+"\n";
        }
    }
    safe_write(path_+"/"+wake_id, tow);
    return;
}

vector<string> Wake_db::list_wakes(){
    vector <string> out;
    for (const auto& entry : filesystem::directory_iterator(path_)) {
        if (entry.is_regular_file()) {
            out.push_back(entry.path().filename().string());
        }
    }

    return out;
}

string Wake_db::make_wake(wake_file input){
    string full_path = new_name(path_);
    string tow;

    tow+="[access]\n";
    for(size_t i=0; i<input.access.size(); i++){
        tow+=trim(input.access[i])+"\n";
    }
    tow+="[macaddr]\n";
    for(size_t i=0; i<input.macs.size(); i++){
        if(is_valid_mac(input.macs[i])){
            tow+=normalize_mac(input.macs[i])+"\n";
        }
    }
    safe_write(full_path, tow);//error fix
    return filesystem::path(full_path).filename().string();//bug fix
}

void Wake_db::add_access(string wake_id, string server_id){
    auto res=read_wake(wake_id);
    if(!res){return;}
    wake_file f = res.value();
    server_id = trim(server_id);
    if (server_id.empty()) return;

    for(size_t i =0; i<f.access.size(); i++){
        if(f.access[i]==server_id){
            return;
        }
    }
    f.access.push_back(server_id);
    update_file(wake_id, f);
    return;
}

void Wake_db::remove_access(string wake_id, string server_id){
    auto res=read_wake(wake_id);
    if(!res){return;}
    wake_file f = res.value();
    size_t index = 0;
    bool found = 0;
    server_id = trim(server_id);

    for(size_t i =0; i<f.access.size(); i++){
        if(f.access[i]==server_id){
            index=i;
            found=1;
            break;
        }
    }
    if(found){
        f.access.erase(f.access.begin()+index);
    }
    update_file(wake_id, f);
    return;
}

bool Wake_db::has_access(string wake_id, string server_id){
    //if(server_id=="DEBUG"){return 1;}
    auto res=read_wake(wake_id);
    if(!res){return 0;}
    wake_file f = res.value();
    server_id = trim(server_id);

    for(size_t i = 0; i<f.access.size(); i++){
        if(f.access[i]==server_id){
            return 1;
        }
    }
    return 0;
}

void Wake_db::add_mac(string wake_id, string mac){
    auto res=read_wake(wake_id);
    if(!res){return;}
    wake_file f = res.value();

    if(is_valid_mac(mac)){
        mac = normalize_mac(mac);
        for(size_t i = 0; i<f.macs.size(); i++){
            if(f.macs[i]==mac){return;}
        }
        f.macs.push_back(mac);
    }
    update_file(wake_id, f);
    return;
}

void Wake_db::remove_mac(string wake_id, string mac){
    auto res=read_wake(wake_id);
    if(!res){return;}
    wake_file f = res.value();
    size_t index =0;
    bool found =0;

    if(!is_valid_mac(mac)){
        return;
    }
    mac=normalize_mac(mac);
    for(size_t i =0; i<f.macs.size(); i++){
        if(f.macs[i]==mac){
            index=i;
            found=1;
            break;
        }
    }
    if(found){
        f.macs.erase(f.macs.begin()+index);
    }
    update_file(wake_id, f);
    return;
}

vector<string> Wake_db::list_macs(string wake_id){
    auto res=read_wake(wake_id);
    if(!res){vector<string> tmp; return tmp;}
    wake_file f = res.value();

    return f.macs;
}

