#include <iostream>
#if defined(__APPLE__) || defined(__linux__)
#include <sys/file.h>
#include <unistd.h>
#endif

import tamagotchi.game;

int main() {
#if defined(__APPLE__) || defined(__linux__)
    const int directory = open(".", O_RDONLY | O_DIRECTORY);
    if (directory < 0 || flock(directory, LOCK_EX | LOCK_NB) != 0) {
        std::cerr << "Папка игры занята или недоступна. Закрой второй экземпляр игры.\n";
        return 1;
    }
#endif
    tama::Game game;
    game.run();
    return 0;
}
