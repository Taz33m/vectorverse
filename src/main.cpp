#include "Application.h"
#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "--snapshot") {
            sf::RenderTexture texture({1280,720});
            Physica::Application app(texture);
            app.snapshot();
            texture.display();
            return texture.getTexture().copyToImage().saveToFile(argv[2]) ? 0 : 1;
        }
        if (argc != 1) {
            std::cerr << "Usage: vectorverse [--snapshot file.png]\n";
            return 2;
        }
        sf::RenderWindow window(sf::VideoMode({1280,720}), "Vectorverse", sf::Style::Titlebar | sf::Style::Close);
        Physica::Application app(window);
        app.run(window);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
