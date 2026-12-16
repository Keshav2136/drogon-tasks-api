#include <drogon/drogon.h>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    const std::string config = argc > 1 ? argv[1] : "config.json";
    try {
        drogon::app().loadConfigFile(config);
    } catch (const std::exception &e) {
        std::cerr << "fatal: cannot load " << config << ": " << e.what() << '\n';
        return EXIT_FAILURE;  // fail fast, never start half-configured
    }
    drogon::app().run();
    return EXIT_SUCCESS;
}
