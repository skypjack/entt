#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void rendering_system(entt::registry &, const context &);

} // namespace pong
