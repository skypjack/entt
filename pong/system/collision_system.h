#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void collision_system(entt::registry &, const context &);

} // namespace pong
