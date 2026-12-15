#pragma once

#include "GameContract.h"

#include <array>
#include <vector>

namespace kitchen {

enum class UiKey { W, A, S, D, Up, Down, Left, Right, E, Escape, Count };
enum class InputAction { Move, Interact, TogglePause };

struct InputCommand {
    InputAction action;
    Direction direction;
};

class InputController {
public:
    void press(UiKey key, bool running);
    void release(UiKey key);
    std::vector<InputCommand> drain(double frameMs);
    void clearGameplay();
    void clearAll();

private:
    std::array<bool, static_cast<std::size_t>(UiKey::Count)> pressed_{};
    std::vector<UiKey> movement_;
    std::vector<InputCommand> pending_;
    double repeatMs_ = 0;
    bool repeatReset_ = false;
};

}
