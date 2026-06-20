#include <cstdlib>
#include <ctime>
#include "GameController.hpp"

int main() {
    // Seed the RNG once so refilled figures are not identical every run.
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    GameController gc;
    gc.StartGame();
    return 0;
}
