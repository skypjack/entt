#include <SDL3/SDL.h>
#include <application/application.h>
#include <application/context.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <component/ai_component.h>
#include <component/ball_component.h>
#include <component/ball_waiting_component.h>
#include <component/davey_component.h>
#include <component/legend_component.h>
#include <component/player_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/score_component.h>
#include <component/velocity_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <imgui.h>
#include <meta/meta.h>
#include <system/ai_system.h>
#include <system/collision_system.h>
#include <system/davey_system.h>
#include <system/hud_system.h>
#include <system/input_system.h>
#include <system/movement_system.h>
#include <system/rendering_system.h>
#include <system/scoring_system.h>

namespace pong {

namespace internal {

static entt::entity paddle(entt::registry &registry, const context &ctx, float x) {
    const auto entity = registry.create();

    registry.emplace<player_component>(entity);
    registry.emplace<position_component>(entity, SDL_FPoint{x, (ctx.logical_height() - paddle_height) * 0.5f});
    registry.emplace<rect_component>(entity, SDL_FRect{0.f, 0.f, paddle_width, paddle_height});
    registry.emplace<velocity_component>(entity);

    return entity;
}

static void ball(entt::registry &registry, const context &ctx) {
    const auto entity = registry.create();

    registry.emplace<ball_component>(entity);
    registry.emplace<position_component>(entity, SDL_FPoint{
        (ctx.logical_width() - ball_size) * 0.5f,
        (ctx.logical_height() - ball_size) * 0.5f
    });
    registry.emplace<rect_component>(entity, SDL_FRect{0.f, 0.f, ball_size, ball_size});
    registry.emplace<velocity_component>(entity);
    registry.emplace<ball_waiting_component>(entity);
}

} // namespace internal

void application::input(entt::registry &registry, const context &ctx, bool &quit) {
    input_system(registry, ctx, quit);

    for(SDL_Event ev; SDL_PollEvent(&ev);) {
        ImGui_ImplSDL3_ProcessEvent(&ev);

        if(ev.type == SDL_EVENT_QUIT) {
            quit = true;
        }
    }
}

void application::update(entt::registry &registry, const context &ctx, const double delta) {
    ai_system(registry, ctx);
    movement_system(registry, ctx, delta);
    collision_system(registry, ctx);
    scoring_system(registry, ctx);
}

void application::draw(entt::registry &registry, const context &ctx, const double delta) const {
    rendering_system(registry, ctx);

    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    davey_system(registry);
    hud_system(registry, ctx, delta);

    ImGui::Render();
    const ImGuiIO &io = ImGui::GetIO();
    SDL_SetRenderScale(ctx, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), ctx);

    SDL_RenderPresent(ctx);
}

int application::run(ai_level level) {
    entt::registry registry{};
    context ctx{};

    meta_setup();
    registry.emplace<score_component>(registry.create());
    internal::paddle(registry, ctx, paddle_margin);
    registry.emplace<ai_component>(internal::paddle(registry, ctx, ctx.logical_width() - paddle_margin - paddle_width), level);
    registry.emplace<davey_component>(registry.create());
    registry.emplace<legend_component>(registry.create());
    internal::ball(registry, ctx);

    auto last = SDL_GetPerformanceCounter();
    bool quit{};

    while(!quit) {
        const auto current = SDL_GetPerformanceCounter();
        const auto delta = (current - last) / static_cast<double>(SDL_GetPerformanceFrequency());
        last = current;

        input(registry, ctx, quit);
        update(registry, ctx, delta);
        draw(registry, ctx, delta);
    }

    return 0;
}

} // namespace pong
