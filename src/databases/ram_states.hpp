#pragma once
#include "json.hpp"
#include <iostream>

using namespace std;
using json = nlohmann::json;

//FOR README: AT STARTUP THEY GO TO THEIR DEFAULT VALUES
//FOR README: THEY DON'T SAVE THE VALUES ON DISK
class State_db{
    public:
        //TODO: ADD MODIFY AND ADD
        //FOR NOW JUST WRITE THE CONFIG AS STARTUP
        State_db(string path);
        void read_db();
        //string add_live(json input);
        void remove_live(string id);
        
        void add_access(string id, string server_id);
        bool has_access(string id, string server_id);
        void remove_access(string id, string server_id);

        //I am exposing the map cuz I am tired of making
        //so many functions for every class
        unordered_map<string, json> mp_;
        //DON'T FORGET TO GET PERMISSION LEVEL FROM USER
        //BEFORE GIVING DATA LIKE "access_ids_milivps"
    private:
        void update_access(string id);
        string path_;
};

