#pragma once
#include <iostream>
#include <vector>
using namespace std;

class Name_db{
    public:
        Name_db(string p, string def);
        void read_db();
        string get_type_name(int type);
        void delete_name(int type);
        void disk_update();
        void set_name(int type, string nm);
        vector<string> get_names();
        void empty_list();
        size_t size_names();
    private:
        string path_;
        vector<string> names_;
};