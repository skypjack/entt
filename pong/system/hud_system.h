#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void hud_system(entt::registry &, const context &, const double);

} // namespace pong
