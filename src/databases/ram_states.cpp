#include "ram_states.hpp"
#include "utils.hpp"
#include <filesystem>
#include <fstream>
#include <algorithm>

State_db::State_db(string path){
    path_=path;
    return;
}

void State_db::read_db(){
    //supported types: string, int, bool
    for (const auto& entry : filesystem::directory_iterator(path_)) {
        if (entry.is_regular_file()) {
            //push_back(entry.path().filename().string())
            ifstream f(entry.path());
            if(!f){
                cerr<<"State_db read_db error while opening file: "<<entry.path().string()<<endl;
                throw runtime_error("State_db read_db error");
            }
            json j;
            string line;
            int switcher =0;
            int idx =0;
            string last="";
            j["access_ids_milivps"]=json::array();
            //FOR README: VALOAREA ASTA NU O POTI ALOCA
            string id = entry.path().filename().string();
            while (getline(f, line))
            {
                line=trim(line);
                if(strto_lower(line)=="[int]"){
                    switcher=1;
                    idx=0;
                    continue;
                }else if(strto_lower(line)=="[bool]"){
                    switcher=2;
                    idx=0;
                    continue;
                }else if(strto_lower(line)=="[string]"){
                    switcher=3;
                    idx=0;
                    continue;
                }else if(strto_lower(line)=="[access]"){
                    switcher=4;
                    idx=0;
                    continue;
                }
                switch (switcher)
                {
                case 0:
                    continue;
                    break;
                case 1:
                    //FOR README: SPECIFY DEFAULT VALUE IF READ FAILS
                    if(idx==0){
                        last=line;
                        if(last=="access_ids_milivps"){
                            last="you_dumbass";
                        }
                        j[last]=0;
                        idx=1;
                        continue;
                    }else if(idx==1){
                        auto temp=can_be_int(line);
                        if(temp){
                            j[last]=temp.value();
                        }
                        idx=2;//to prevent over write (i think, idk i am tired)
                        continue;
                    }
                    break;
                case 2:
                    if(idx==0){
                        last=line;
                        if(last=="access_ids_milivps"){
                            last="you_dumbass";
                        }
                        j[last]=false;
                        idx=1;
                        continue;
                    }else if(idx ==1){
                        line=strto_lower(line);
                        auto temp=can_be_bool(line);
                        if(temp){
                            j[last]=temp.value();
                        }
                        idx=2;
                        continue;
                    }
                    break;
                case 3:
                    if(idx==0){
                        last=line;
                        if(last=="access_ids_milivps"){
                            last="you_dumbass";
                        }
                        j[last]="";
                        idx=1;
                        continue;
                    }else if(idx==1){
                        j[last]=line;
                        idx=2;
                        continue;
                    }
                    break;
                case 4:
                    if(line!=""){
                        j["access_ids_milivps"].push_back(line);
                    }
                    continue;
                default:
                    continue;
                }
            }
            mp_.insert({id, j});
        }
    }
    
    return;
}

void State_db::remove_live(string id){
    error_code ec;
    if(!filesystem::remove(path_+"/"+id, ec)){
        if(ec){
            cerr<<"ERROR at state_db remove_line. id: "<<id<<endl;
        }
    }
    mp_.erase(id);
}

void State_db::update_access(string id){
    ifstream f(path_+"/"+id);
    //now that I am here i should check if there are
    //any open files that i forgot to close
    if(!f){
        cerr<<"State_db update_access error while opening file: "<<id<<endl;
        throw runtime_error("State_db read_db error");
    }
    string tow="";
    string line;
    bool done=0;
    bool can_go=0;
    while(getline(f, line)){
        if(strto_lower(trim(line))=="[access]"&&!done){
            tow+=line+"\n";
            for (const auto& item : mp_.at(id)["access_ids_milivps"]) {
                tow+=item.get<string>()+"\n";
            }
            done=true;
        }
        if(!done||can_go){
            tow+=line+"\n";
        }else if(strto_lower(trim(line))=="[int]"||
        strto_lower(trim(line))=="[bool]"
        ||strto_lower(trim(line))=="[string]"){
            can_go=true;
            tow+=line+"\n";
        }
    }
    f.close();
    safe_write(path_+"/"+id, tow);
    return;
}

void State_db::add_access(string id, string server_id){
    mp_.at(id)["access_ids_milivps"].push_back(trim(server_id));
    update_access(id);
    return;
}

void State_db::remove_access(string id, string server_id){
    server_id=trim(server_id);
    mp_.at(id)["access_ids_milivps"].erase(remove(
        mp_.at(id)["access_ids_milivps"].begin(),
        mp_.at(id)["access_ids_milivps"].end(),
        server_id), mp_.at(id)["access_ids_milivps"].end());
    update_access(id);
    return;
}

bool State_db::has_access(string id, string server_id){
    server_id=trim(server_id);
    //if(server_id=="DEBUG"){return true;}
    for (const auto& item : mp_.at(id)["access_ids_milivps"]) {
        if(item==server_id){
            return 1;
        }
    }
    return 0;
}