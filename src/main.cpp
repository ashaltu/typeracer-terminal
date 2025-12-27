#include <iostream>
#include <locale>

#include "game.hpp"

int main() {
    try {
        typeracer::Game game;
        game.Run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
