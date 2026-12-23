#include <SDL3/SDL_rect.h>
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
#include <entt/meta/factory.hpp>
#include <meta/meta.h>

namespace pong {

void meta_setup() {
    entt::meta_factory<SDL_FPoint>()
        .type("sdl_fpoint")
        .data<&SDL_FPoint::x>("x")
        .data<&SDL_FPoint::y>("y");

    entt::meta_factory<SDL_FRect>()
        .type("sdl_frect")
        .data<&SDL_FRect::x>("x")
        .data<&SDL_FRect::y>("y")
        .data<&SDL_FRect::w>("w")
        .data<&SDL_FRect::h>("h");

    entt::meta_factory<ai_component>()
        .type("ai")
        .data<&ai_component::level>("level");

    entt::meta_factory<ball_component>()
        .type("ball");

    entt::meta_factory<ball_waiting_component>()
        .type("ball_waiting");

    entt::meta_factory<davey_component>()
        .type("davey")
        .data<&davey_component::visible>("visible");

    entt::meta_factory<legend_component>()
        .type("legend")
        .data<&legend_component::alpha>("alpha");

    entt::meta_factory<player_component>()
        .type("player");

    entt::meta_factory<position_component>()
        .type("position")
        .base<SDL_FPoint>();

    entt::meta_factory<rect_component>()
        .type("rect")
        .base<SDL_FRect>();

    entt::meta_factory<score_component>()
        .type("score")
        .data<&score_component::left>("left")
        .data<&score_component::right>("right")
        .data<&score_component::alpha>("alpha");

    entt::meta_factory<velocity_component>()
        .type("velocity")
        .data<&velocity_component::dx>("dx")
        .data<&velocity_component::dy>("dy");
}

} // namespace pong
