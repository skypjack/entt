#include <string>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <application/context.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/score_component.h>
#include <entt/entity/registry.hpp>
#include <system/rendering_system.h>

namespace pong {

void rendering_system(entt::registry &registry, const context &ctx) {
    SDL_SetRenderLogicalPresentation(ctx, ctx.logical_width(), ctx.logical_height(), SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(ctx, 0u, 0u, 0u, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(ctx);
    SDL_SetRenderDrawColor(ctx, 255u, 255u, 255u, SDL_ALPHA_OPAQUE);

    for(auto [entity, position, rect]: registry.view<position_component, rect_component>().each()) {
        const SDL_FRect element{position.x, position.y, rect.w, rect.h};
        SDL_RenderFillRect(ctx, &element);
    }

    for(auto [entity, score]: registry.view<score_component>().each()) {
        const auto title = std::string{"pong "} + std::to_string(score.left) + " - " + std::to_string(score.right);

        if(title != SDL_GetWindowTitle(ctx)) {
            SDL_SetWindowTitle(ctx, title.c_str());
        }
    }

    SDL_SetRenderLogicalPresentation(ctx, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
}

} // namespace pong
