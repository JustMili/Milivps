#pragma once
#include <iostream>
#include <vector>
#include <optional>
using namespace std;

struct wake_file{
    vector<string> access;
    vector<string> macs;
};

class Wake_db{
    public:
        Wake_db(string path);
        vector<string> list_wakes();
        string make_wake(wake_file input);
        //DO NOT FORGET TO CHECK USER POWER
        void add_access(string wake_id, string server_id);
        void remove_access(string wake_id, string server_id);
        bool has_access(string wake_id, string server_id);
        void add_mac(string wake_id, string mac);
        void remove_mac(string wake_id, string mac);
        //CHECK access SERVER WHEN LIST MACS
        vector<string> list_macs(string wake_id);
    private:
        string path_;
        optional<wake_file> read_wake(string wake_id);
        void update_file(string wake_id, wake_file input);
        //DON'T FORGET TO CHECK IF MAC IS VALID
        //DON'T FORGET TRIM
};