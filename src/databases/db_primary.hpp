#pragma once
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

struct user_refr{
    string id;
    size_t extended_i = -1;
};

struct user_info{
    string auth;
    int level=2;
};

struct server{
    string id;
    size_t extended_i = -1;
};

struct server_info{
    string auth;
    int64_t last_ping=-1;//i heard it's better than long long
    int level=-1;
};
//i am so fucking tired so for now there are 2 types of users:
//user type 0: can do everything
//user type 1: everything except user accounts
//user type 2: everything except user accounts and deleting things
//i am going to categorize actions into groups
class User_db {
    public:
        User_db(string p);
        void add_user(string name, int level=2);
        void read_db();
        void add_user_live(string name, int level=2);
        int get_user(string id);
        void debug_vector_size();
        bool is_valid(string id, string auth);
        bool is_allowed(string id, string group, string action);
    private:
        void _sort_yourself();
        static bool user_id_comp(const user_refr& a, const string&id);
        static bool user_comp(const user_refr& a, const user_refr& b);
        vector<user_refr> users_;
        vector<user_info> usr_data_;
        string path_;
};

class Server_db{
    public:
        Server_db(string p);
        void add_server(string name, int type=0);
        void add_server_live(string name, int type=0);
        void read_db();
        int get_server(string id);
        void debug_vector_size();
        int64_t get_timestamp(string id);
        bool is_valid(string id, string auth);
    private:
        void _sort_yourself();
        static bool server_comp(const server& a, const server& b);
        static bool comp_search_id(const server& a, const string&id);
        vector<server> servers_;
        vector<server_info> sv_data_;
        string path_;
};