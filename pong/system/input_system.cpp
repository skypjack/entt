#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_scancode.h>
#include <application/context.h>
#include <component/ai_component.h>
#include <component/ball_waiting_component.h>
#include <component/davey_component.h>
#include <component/player_component.h>
#include <component/position_component.h>
#include <component/velocity_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <system/input_system.h>
#include <vector>

namespace pong {

void input_system(entt::registry &registry, const context &ctx, bool &quit) {
    const auto *keys = SDL_GetKeyboardState(nullptr);

    if(keys[SDL_SCANCODE_ESCAPE]) {
        quit = true;
    }

    // SDL_GetKeyboardState is level-based, so the previous state is needed to spot a press
    static bool previous_tab{};
    static bool previous_f1{};

    const auto tab = keys[SDL_SCANCODE_TAB] != 0;
    const auto f1 = keys[SDL_SCANCODE_F1] != 0;

    if(tab && !previous_tab) {
        for(auto [entity, ai]: registry.view<ai_component>().each()) {
            ai.level = ai.level == ai_level::hard ? ai_level::dumb : static_cast<ai_level>(static_cast<int>(ai.level) + 1);
        }
    }

    if(f1 && !previous_f1) {
        for(auto [entity, davey]: registry.view<davey_component>().each()) {
            davey.visible = !davey.visible;
        }
    }

    previous_tab = tab;
    previous_f1 = f1;

    bool moved{};

    for(auto [entity, position, velocity]: registry.view<player_component, position_component, velocity_component>().each()) {
        if(registry.any_of<ai_component>(entity)) {
            continue; // the ai paddle is driven by ai_system
        }

        velocity.dy = paddle_speed * (static_cast<float>(keys[SDL_SCANCODE_S]) - static_cast<float>(keys[SDL_SCANCODE_W]));
        moved |= velocity.dy != 0.f;
    }

    // a parked ball starts moving when the player moves the paddle
    if(moved) {
        std::vector<entt::entity> serving; // entities are collected before mutating the registry
        registry.view<ball_waiting_component>().each([&](entt::entity entity) { serving.push_back(entity); });

        for(const auto entity: serving) {
            registry.remove<ball_waiting_component>(entity);

            auto &velocity = registry.get<velocity_component>(entity);
            velocity.dx = ball_speed * 0.8f;
            velocity.dy = 0.f;
        }
    }
}

} // namespace pong
