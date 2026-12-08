#include <iostream>
#include <string>

#include "ui/app.hpp"

int main(int argc, char** argv) {
    std::string font_path;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if ((argument == "--font" || argument == "-f") && index + 1 < argc) {
            font_path = argv[++index];
        } else if (argument == "--help" || argument == "-h") {
            std::cout << "GameBoy hub - Snake, Hangman and Wordle\n"
                      << "Usage: gameboy [--font <path-to-ttf>]\n";
            return 0;
        } else {
            std::cerr << "Unknown argument: " << argument << "\n";
            std::cerr << "Usage: gameboy [--font <path-to-ttf>]\n";
            return 2;
        }
    }

    gameboy::ui::App app;
    if (!app.load_font(font_path)) {
        std::cerr << "No usable TrueType font was found.\n"
                  << "Pass one explicitly, for example:\n"
                  << "  gameboy --font C:/Windows/Fonts/arial.ttf\n";
        return 1;
    }

    return app.run();
}
