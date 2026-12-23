#pragma once

#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

void scoring_system(entt::registry &, const context &);

} // namespace pong
