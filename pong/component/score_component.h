#pragma once

namespace pong {

// Left player is on the left side of the window, right player is on the right one.
struct score_component {
    int left{};
    int right{};
    float alpha{1.f}; // opacity of the score label, faded out by the ball when it crosses it
};

} // namespace pong
