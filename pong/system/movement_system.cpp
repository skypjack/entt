#include <algorithm>
#include <application/context.h>
#include <component/player_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/velocity_component.h>
#include <entt/entity/registry.hpp>
#include <system/movement_system.h>

namespace pong {

void movement_system(entt::registry &registry, const context &ctx, const double delta) {
    for(auto [entity, position, velocity, rect]: registry.view<position_component, velocity_component, rect_component>().each()) {
        position.x += velocity.dx * delta;
        position.y += velocity.dy * delta;

        if(registry.any_of<player_component>(entity)) {
            position.y = std::clamp(position.y, 0.f, ctx.logical_height() - rect.h);
        }
    }
}

} // namespace pong
