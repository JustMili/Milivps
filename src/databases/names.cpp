#include "names.hpp"
#include <filesystem>
#include "utils.hpp"
#include <fstream>

//look this is a shitty script and a shitty method. I know
//This whole "name" "database" is useless so I don't care
Name_db::Name_db(string p, string def){
    path_=p;//the path should be for a file not for a folder
    if(!filesystem::exists(path_)){
        safe_write(path_, def);
    }
}

void Name_db::read_db(){
    ifstream file(path_);

    if(!file){
        cerr<<"Name_db error at read_db : can't open file"<<endl;
        throw runtime_error("Name_db: Can't open the file.");
    }
    empty_list();
    string line;
    while(getline(file, line)){
        string temp="";
        if(trim_sv(line)==""){names_.push_back(temp);continue;}//FOR README: TRIM EMPTY REJECT
        names_.push_back(trim(line));
        //FOR README
        //you can still assign deleted types cuz you can't
        //delete the number only the string name associated to it
    }
    return;
}

string Name_db::get_type_name(int type){
    if(type<0){
        cerr<<"WARNING: get_type_name() type is invalid. type: '"<<type<<"'. Returning empty string."<<endl;
        return "";
    }
    
    ifstream file(path_);
    if(!file){
        cerr<<"Name_db error at get_type_name: can't open file"<<endl;
        throw runtime_error("Name_db: Can't open the file.");
    }
    size_t counter=0;
    string rsp = "";
    string line;
    while(getline(file, line)){
        if(counter==static_cast<size_t>(type)){//cuz I am tired of warnings
            rsp=line;break;
        }
        counter++;
    }
    return trim(rsp);
}

size_t Name_db::size_names(){
    size_t counter=0;
    ifstream file(path_);
    if(!file){
        cerr<<"Name_db error at size_names: can't open file"<<endl;
        throw runtime_error("Name_db: Can't open the file.");
    }

    string line;
    while(getline(file, line)){
        counter++;
    }
    return counter;
}

void Name_db::disk_update(){
    string to_w="";
    for(size_t i=0; i<names_.size(); i++){
        to_w+=names_[i]+"\n";
    }
    safe_write(path_, to_w);
    return;
}

void Name_db::delete_name(int type){
    read_db();
    if(type<0 || static_cast<size_t>(type)>=names_.size()){
        cerr<<"ERROR: delete_name() type is invalid. type: '"<<type<<"'. Action failed. Nothing happened."<<endl;
        return;
    }
    names_[type]="";
    disk_update();
    empty_list();
    return;
}

void Name_db::set_name(int type, string nm){
    if(type<0){
        cerr<<"ERROR: set_name() type is invalid. type: '"<<type<<"'. Action failed. Nothing happened."<<endl;
        return;
    }
    read_db();
    if (static_cast<size_t>(type) >= names_.size()) {
        names_.resize(type + 1);
    }
    names_[type]=nm;
    disk_update();
    empty_list();
    return;
}

void Name_db::empty_list(){
    names_.clear();
    return;
}

vector<string> Name_db::get_names(){
    ifstream file(path_);
    if(!file){
        cerr<<"Name_db error at get_names: can't open file"<<endl;
        throw runtime_error("Name_db: Can't open the file.");
    }

    string line;
    vector<string> rsp;
    while(getline(file, line)){
        rsp.push_back(trim(line));
    }
    return rsp;
}