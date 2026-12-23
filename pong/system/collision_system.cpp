#include <algorithm>
#include <cmath>
#include <application/context.h>
#include <component/ball_component.h>
#include <component/player_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/velocity_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <system/collision_system.h>

namespace pong {

void collision_system(entt::registry &registry, const context &ctx) {
    for(auto [ball, position, velocity, rect]: registry.view<ball_component, position_component, velocity_component, rect_component>().each()) {
        // the ball bounces on the horizontal edges of the window
        if(position.y <= 0.f) {
            position.y = 0.f;
            velocity.dy = std::abs(velocity.dy);
        } else if(auto bottom = position.y + rect.h; bottom >= ctx.logical_height()) {
            position.y = ctx.logical_height() - rect.h;
            velocity.dy = -std::abs(velocity.dy);
        }

        for(auto [paddle, pposition, prect]: registry.view<player_component, position_component, rect_component>().each()) {
            const SDL_FRect ball_rect{position.x, position.y, rect.w, rect.h};
            const SDL_FRect paddle_rect{pposition.x, pposition.y, prect.w, prect.h};

            if(ball_rect.x + ball_rect.w < paddle_rect.x || ball_rect.x > paddle_rect.x + paddle_rect.w
               || ball_rect.y + ball_rect.h < paddle_rect.y || ball_rect.y > paddle_rect.y + paddle_rect.h) {
                continue;
            }

            // the hit point on the paddle controls the outgoing angle
            const auto direction = pposition.x < position.x ? 1.f : -1.f;
            const auto offset = (position.y + rect.h * 0.5f - (pposition.y + prect.h * 0.5f)) / (prect.h * 0.5f);

            velocity.dx = direction * ball_speed * 0.8f;
            velocity.dy = std::clamp(offset, -1.f, 1.f) * ball_speed;
        }
    }
}

} // namespace pong
