#pragma once
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

struct user_refr{
    string id;
    int extended_i=-1;//it doesn't make sense to keep size_t if max is int
    uint64_t last_tick =0;
};

struct user_info{
    string auth="";
    int level=2;
};

struct server{
    string id;
    int extended_i=-1;
    uint64_t last_tick =0;
};

struct server_info{
    string auth="";
    uint64_t last_ping=-1;//i heard it's better than long long
    int type=-1;
};
//i am so fucking tired so for now there are 2 types of users:
//user type 0: can do everything
//user type 1: everything except user accounts
//user type 2: everything except user accounts and deleting things
//i am going to categorize actions into groups
class User_db {
    public:
        User_db(string p, size_t max=250);
        void add_user(string name, int level=2);
        void read_db();
        void read_one(string id);
        void replace(string id, int i_small=-1, int i_big=-1);
        void add_user_live(string name, int level=2);
        int get_user(string id);
        void debug_vector_size();
        bool is_valid(string id, string auth);
        bool is_allowed(string id, string group, string action);
        void delete_user(string id);
        vector<string> list_users();
    private:
        void _sort_yourself();
        static bool user_id_comp(const user_refr& a, const string&id);
        static bool user_comp(const user_refr& a, const user_refr& b);
        static bool min_comp(user_refr&a, user_refr&b);
        int get_min_called();
        vector<user_refr> users_;
        vector<user_info> usr_data_;
        string path_;
        uint64_t tick_=0;
        size_t max_;
};

class Server_db{
    public:
        Server_db(string p, size_t max=2000);
        void add_server(string name, int type=0);
        void add_server_live(string name, int type=0);
        void read_db();
        int get_server(string id);
        void debug_vector_size();
        void replace(string id, int i_small, int i_big);
        void read_one(string id);
        vector<string> list_servers();
        
        int64_t get_timestamp(string id);
        bool is_valid(string id, string auth);
        void delete_server(string id);
        bool is_online(string id);
        void update_timestamp(string id);
    private:
        void _sort_yourself();
        static bool server_comp(const server& a, const server& b);
        static bool comp_search_id(const server& a, const string&id);
        static bool min_comp(server&a, server&b);
        int get_min_called();
        vector<server> servers_;
        vector<server_info> sv_data_;
        string path_;
        size_t max_;
        uint64_t tick_=0;
};