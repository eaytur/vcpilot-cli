#include "cli.hpp"

#include <iostream>

int main(int argc, char** argv) {
    return run({argv + 1, argv + argc}, connected_screens, std::cout, std::cerr);
}
