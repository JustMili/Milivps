#include "art.hpp"
#include <iostream>
using namespace std;

void startup_title(){
    cout<<
    R"(
 __  __ _ _ _                 
|  \/  (_) (_)_   ___ __  ___ 
| |\/| | | | \ \ / / '_ \/ __|
| |  | | | | |\ V /| |_) \__ \
|_|  |_|_|_|_| \_/ | .__/|___/
                   |_|        
    )"
    <<endl;
    return;
}

void startup_info(){
    cout<<"version: 0.1.0 (SUPER BETA)"<<endl;
    //so much shit to add and fix i can't even call it beta
}