#pragma once

#include "Shared/GameContract.h"

#include <utility>

namespace kitchen::core {

class Player {
public:
    Player() = default;
    Player(GridPos position, Direction facing) : position_(position), facing_(facing) {}

    GridPos position() const { return position_; }
    Direction facing() const { return facing_; }
    const Item& held() const { return held_; }
    bool emptyHand() const { return held_.kind == ItemKind::None; }

    bool face(Direction direction) {
        return std::exchange(facing_, direction) != direction;
    }

    void walkTo(GridPos position) { position_ = position; }
    void receive(Item item) { held_ = std::move(item); }
    Item release() { return std::exchange(held_, Item{}); }

private:
    GridPos position_;
    Direction facing_ = Direction::Up;
    Item held_;
};

} // namespace kitchen::core
