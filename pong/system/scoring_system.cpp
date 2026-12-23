#include <application/context.h>
#include <component/ball_component.h>
#include <component/ball_waiting_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/score_component.h>
#include <component/velocity_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <system/scoring_system.h>

namespace pong {

void scoring_system(entt::registry &registry, const context &ctx) {
    for(auto [entity, score]: registry.view<score_component>().each()) {
        for(auto [entity, position, velocity, rect]: registry.view<ball_component, position_component, velocity_component, rect_component>().each()) {
            if(position.x + rect.w <= 0.f) {
                score.right += 1;
            } else if(position.x >= ctx.logical_width()) {
                score.left += 1;
            } else {
                continue;
            }

            position.x = (ctx.logical_width() - rect.w) * 0.5f;
            position.y = (ctx.logical_height() - rect.h) * 0.5f;
            velocity.dx = 0.f;
            velocity.dy = 0.f;
            registry.emplace<ball_waiting_component>(entity);
        }
    }
}

} // namespace pong
