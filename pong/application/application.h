#pragma once

#include <component/ai_component.h>
#include <entt/entity/fwd.hpp>

namespace pong {

struct context;

class application {
public:
    int run(ai_level level = ai_level::normal);

private:
    void update(entt::registry &, const context &, const double);
    void draw(entt::registry &, const context &, const double) const;
    void input(entt::registry &, const context &, bool &);
};

} // namespace pong
