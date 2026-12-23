#include <component/davey_component.h>
#include <entt/entity/registry.hpp>
#include <entt/tools/davey.hpp>
#include <imgui.h>
#include <system/davey_system.h>

namespace pong {

void davey_system(entt::registry &registry) {
    for(auto [entity, davey]: registry.view<davey_component>().each()) {
        if(!davey.visible) {
            continue;
        }

        ImGui::Begin("Davey - Registry Introspection - Demo");
        entt::davey(registry);
        ImGui::End();
    }
}

} // namespace pong
