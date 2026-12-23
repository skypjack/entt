#include <cmath>
#include <application/context.h>
#include <component/ai_component.h>
#include <component/ball_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/velocity_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <system/ai_system.h>

namespace pong {

void ai_system(entt::registry &registry, const context &ctx) {
    for(auto [entity, ai, position, rect, velocity]: registry.view<ai_component, position_component, rect_component, velocity_component>().each()) {
        const auto centre = position.y + rect.h * 0.5f;

        for(auto [ball, ball_position, ball_rect, ball_velocity]: registry.view<const ball_component, const position_component, const rect_component, const velocity_component>().each()) {
            auto target = ctx.logical_height() * 0.5f; // by default the paddle aims at the middle of the screen
            auto speed = paddle_speed;
            auto slack = rect.h * 0.25f;
            const auto incoming = ball_velocity.dx > 0.f;

            switch(ai.level) {
            case ai_level::dumb:
                target = ball_position.y; // it follows the ball even when it's moving away
                speed *= 0.6f;
                slack *= 2.f;
                break;
            case ai_level::normal:
                if(incoming) {
                    target = ball_position.y;
                }
                break;
            case ai_level::hard:
                if(incoming) {
                    // the ball is expected where it will be when it reaches the paddle
                    const auto time = (ctx.logical_width() - ball_position.x) / ball_velocity.dx;
                    const auto period = 2.f * (ctx.logical_height() - ball_rect.h);
                    auto y = std::fmod(ball_position.y + ball_velocity.dy * time, period);

                    if(y < 0.f) {
                        y += period;
                    }

                    target = y > period * 0.5f ? period - y : y;
                }
                break;
            }

            const auto diff = target - centre;
            velocity.dy = std::abs(diff) < slack ? 0.f : speed * ((diff > 0.f) ? 1.f : -1.f);
        }
    }
}

} // namespace pong
