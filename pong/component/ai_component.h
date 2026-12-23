#pragma once

namespace pong {

enum class ai_level {
    dumb,
    normal,
    hard
};

struct ai_component {
    ai_level level{ai_level::normal};
};

} // namespace pong
