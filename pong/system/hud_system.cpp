#include <algorithm>
#include <string>
#include <application/context.h>
#include <component/ai_component.h>
#include <component/ball_component.h>
#include <component/legend_component.h>
#include <component/position_component.h>
#include <component/rect_component.h>
#include <component/score_component.h>
#include <config.h>
#include <entt/entity/registry.hpp>
#include <imgui.h>
#include <system/hud_system.h>

namespace pong {

namespace {

constexpr auto level_name(ai_level level) {
    return level == ai_level::dumb ? "dumb" : level == ai_level::hard ? "hard" : "normal";
}

} // namespace

void hud_system(entt::registry &registry, const context &ctx, const double delta) {
    auto level{"normal"};
    registry.view<const ai_component>().each([&](const ai_component &ai) { level = level_name(ai.level); });

    // the letterboxed viewport of the renderer, in ImGui units
    const auto &io = ImGui::GetIO();
    const auto scale = std::min(io.DisplaySize.x / ctx.logical_width(), io.DisplaySize.y / ctx.logical_height());
    const auto left = (io.DisplaySize.x - ctx.logical_width() * scale) * 0.5f;
    const auto top = (io.DisplaySize.y - ctx.logical_height() * scale) * 0.5f;
    const auto height = ImGui::GetFontSize();
    bool crossed_top{};
    bool crossed_bottom{};

    for(auto [ball, position, rect]: registry.view<const ball_component, const position_component, const rect_component>().each()) {
        crossed_top |= position.y <= hud_height;
        crossed_bottom |= position.y + rect.h >= ctx.logical_height() - hud_height;
    }

    const auto fade = [&](auto &alpha, bool crossed) {
        alpha += ((crossed ? 0.f : 1.f) - alpha) * static_cast<float>(delta) * 10.f;
    };

    // the HUD lives in logical units like everything else, so it scales with the window and never leaves the viewport
    const auto draw = [&](const char *text, float band, float size, float alpha) {
        const auto scaled = size * scale;
        const auto width = ImGui::CalcTextSize(text).x * scaled / height;
        ImGui::GetBackgroundDrawList()->AddText(ImGui::GetFont(), scaled, ImVec2{
            std::clamp((io.DisplaySize.x - width) * 0.5f, 0.f, io.DisplaySize.x - width),
            std::clamp(band + (hud_height * scale - scaled) * 0.5f, 0.f, io.DisplaySize.y - scaled)
        }, ImGui::GetColorU32(ImVec4{1.f, 1.f, 1.f, alpha}), text);
    };

    for(auto [entity, score]: registry.view<score_component>().each()) {
        fade(score.alpha, crossed_top);
        const std::string text{"player " + std::to_string(score.left) + " - " + std::to_string(score.right) + " opponent (" + level + ")"};
        draw(text.c_str(), top, hud_height * 2.f, score.alpha);
    }

    for(auto [entity, legend]: registry.view<legend_component>().each()) {
        fade(legend.alpha, crossed_bottom);
        draw("W/S move - TAB difficulty - F1 davey", top + (ctx.logical_height() - hud_height) * scale, hud_height, legend.alpha);
    }
}

} // namespace pong
