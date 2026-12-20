#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <cstdlib>

namespace {
int runGame(int argc, char **argv) {
    // SDL_UIKitRunApp keeps UIKit alive after its callback returns. This
    // device build has no native screen to display once SDL_main tears down
    // the game window. Let SDL_main finish saving and unwind before exiting.
    const int status = SDL_main(argc, argv);
    std::exit(status);
}
}

int main(int argc, char **argv) {
    return SDL_UIKitRunApp(argc, argv, runGame);
}
