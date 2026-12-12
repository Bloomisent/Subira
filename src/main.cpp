#include <cstdlib>
#include <iostream>
#include <fstream>

#include "include/lexer.hpp"

int main(int argc, char** argv){
    if (argc >= 1){
        std::cout << "Inadequate amount of arguments\n";
        exit(1);
        return 1;
    }
    std::ifstream input(argv[1]);
    return 0;
}
