#include "names.hpp"
#include <filesystem>
#include "utils.hpp"
#include <fstream>

Name_db::Name_db(string p, string def){
    path_=p;//the path should be for a file not for a folder
    if(!filesystem::exists(path_)){
        safe_write(path_, def);//default type 0
    }
}

void Name_db::read_db(){
    ifstream file(path_);

    if(!file){
        cerr<<"Name_db error at read_db : can't open file"<<endl;
        throw runtime_error("Name_db: Can't open the file.");
    }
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
    if(type<0 || type>=names_.size()){
        cerr<<"WARNING: get_type_name() type is invalid. type: '"<<type<<"'. Returning empty string."<<endl;
        return "";
    }
    return names_[type];
}

size_t Name_db::size_names(){
    return names_.size();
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
    if(type<0 || type>=names_.size()){
        cerr<<"ERROR: delete_name() type is invalid. type: '"<<type<<"'. Action failed. Nothing happened."<<endl;
        return;
    }
    names_[type]="";
    disk_update();
    return;
}

void Name_db::set_name(int type, string nm){
    if(type<0){
        cerr<<"ERROR: set_name() type is invalid. type: '"<<type<<"'. Action failed. Nothing happened."<<endl;
        return;
    }
    if (type >= names_.size()) {
        names_.resize(type + 1);
    }
    names_[type]=nm;
    disk_update();
    return;
}