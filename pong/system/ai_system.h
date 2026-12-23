#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void ai_system(entt::registry &, const context &);

} // namespace pong
