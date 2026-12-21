#include "utils.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <exception>
#include <cstring>
#include <cctype>
#include <algorithm>
#include <filesystem>
using namespace std;
using namespace std::filesystem;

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
        /*if(line_data.name == "cert_path"){
            out.cert_path = line_data.data;
        }else if(line_data.name == "key_path"){
            out.key_path=line_data.data;
        }*/
        if(line_data.name=="data_dir"){
            out.data_folder=line_data.data;
        }
        else if(line_data.name=="port"){
            out.port=line_data.data;
        }
    }
    return out;
}

bool make_basic_dirs(string root_p){
    error_code ecc;
    create_directories(root_p+"/servers", ecc);
    if(ecc){cerr<<"Error creating folder: "<<root_p+"/servers"<<endl; return 0;}
    return 1;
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