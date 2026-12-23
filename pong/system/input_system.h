#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void input_system(entt::registry &, const context &, bool &);

} // namespace pong
