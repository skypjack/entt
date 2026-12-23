#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <application/context.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <imgui.h>

namespace pong {

context::context():
    sdl_window{SDL_CreateWindow("pong", logical_width(), logical_height(), SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED)},
    sdl_renderer{SDL_CreateRenderer(sdl_window, nullptr)}
{
    SDL_SetRenderVSync(sdl_renderer, SDL_RENDERER_VSYNC_ADAPTIVE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplSDL3_InitForSDLRenderer(sdl_window, sdl_renderer);
    ImGui_ImplSDLRenderer3_Init(sdl_renderer);
}

context::~context() {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();

    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(sdl_window);
}

SDL_Window *context::window() const noexcept {
    return sdl_window;
}

SDL_Renderer *context::renderer() const noexcept {
    return sdl_renderer;
}

context::operator SDL_Window *() const noexcept {
    return sdl_window;
}

context::operator SDL_Renderer *() const noexcept {
    return sdl_renderer;
}

} // namespace pong
