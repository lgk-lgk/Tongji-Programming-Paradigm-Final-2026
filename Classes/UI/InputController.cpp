#include "InputController.h"

#include <algorithm>

namespace kitchen {
namespace {

Direction directionFor(UiKey key) {
    switch (key) {
    case UiKey::S:
    case UiKey::Down: return Direction::Down;
    case UiKey::A:
    case UiKey::Left: return Direction::Left;
    case UiKey::D:
    case UiKey::Right: return Direction::Right;
    default: return Direction::Up;
    }
}

}

void InputController::press(UiKey key, bool running) {
    if (key == UiKey::Count) return;
    const auto index = static_cast<std::size_t>(key);
    if (pressed_[index]) return;
    pressed_[index] = true;
    if (key == UiKey::Escape) {
        pending_.push_back({InputAction::TogglePause, Direction::Up});
    } else if (running && key == UiKey::E) {
        pending_.push_back({InputAction::Interact, Direction::Up});
    } else if (running) {
        movement_.push_back(key);
        repeatMs_ = 0;
        repeatReset_ = true;
        pending_.push_back({InputAction::Move, directionFor(key)});
    }
}

void InputController::release(UiKey key) {
    if (key == UiKey::Count) return;
    pressed_[static_cast<std::size_t>(key)] = false;
    const auto held = std::find(movement_.begin(), movement_.end(), key);
    if (held == movement_.end()) return;
    if (key == movement_.back()) {
        repeatMs_ = 0;
        repeatReset_ = true;
    }
    movement_.erase(held);
}

std::vector<InputCommand> InputController::drain(double frameMs) {
    if (!movement_.empty() && !repeatReset_) {
        repeatMs_ += frameMs;
        if (repeatMs_ >= kMoveRepeatMs) {
            pending_.push_back({InputAction::Move, directionFor(movement_.back())});
            repeatMs_ = 0;
        }
    }
    repeatReset_ = false;
    std::vector<InputCommand> commands;
    commands.swap(pending_);
    return commands;
}

void InputController::clearGameplay() {
    movement_.clear();
    pending_.clear();
    repeatMs_ = 0;
    repeatReset_ = false;
}

void InputController::clearAll() {
    clearGameplay();
    pressed_.fill(false);
}

}
