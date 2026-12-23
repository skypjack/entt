#include <application/application.h>
#include <component/ai_component.h>
#include <cstdio>
#include <string_view>

auto main(int argc, char *argv[]) -> int {
    pong::application application{};

    if(argc <= 1) {
        return application.run();
    }

    const auto level = std::string_view{argv[1]};

    if(level == "dumb") {
        return application.run(pong::ai_level::dumb);
    }

    if(level == "normal") {
        return application.run(pong::ai_level::normal);
    }

    if(level == "hard") {
        return application.run(pong::ai_level::hard);
    }

    std::fprintf(stderr, "usage: pong [dumb|normal|hard]\n");

    return 1;
}
