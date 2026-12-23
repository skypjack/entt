include(FetchContent)

# Fetch SDL3 and ImGui

include(FetchSDL3)
include(FetchImGui)

add_executable(pong pong.cpp)

set_target_properties(pong PROPERTIES CXX_EXTENSIONS OFF)

target_compile_definitions(pong PRIVATE NOMINMAX)

target_sources(pong PRIVATE
    application/application.cpp
    application/context.cpp
    meta/meta.cpp
    system/ai_system.cpp
    system/collision_system.cpp
    system/davey_system.cpp
    system/hud_system.cpp
    system/input_system.cpp
    system/movement_system.cpp
    system/rendering_system.cpp
    system/scoring_system.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
)

target_link_libraries(pong PRIVATE EnTT::EnTT SDL3::SDL3)

target_include_directories(pong PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${imgui_SOURCE_DIR})
