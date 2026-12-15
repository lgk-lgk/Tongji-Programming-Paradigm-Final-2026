#pragma once

#include "Shared/GameContract.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <utility>

namespace kitchen::core {

constexpr Millis kNoBoundary = std::numeric_limits<Millis>::max();

inline Millis boundaryAfter(Millis now, Millis delay) {
    return delay > kNoBoundary - now ? kNoBoundary : now + delay;
}

inline void incrementStat(int& value, int amount = 1) {
    value += std::min(amount, std::numeric_limits<int>::max() - value);
}

inline std::optional<GridPos> offset(Direction direction) {
    switch (direction) {
    case Direction::Up: return GridPos{0, -1};
    case Direction::Down: return GridPos{0, 1};
    case Direction::Left: return GridPos{-1, 0};
    case Direction::Right: return GridPos{1, 0};
    }
    return std::nullopt;
}

inline GridPos add(GridPos a, GridPos b) {
    return {a.x + b.x, a.y + b.y};
}

inline GameEvent eventAt(EventType type, Millis now, StationId station = kNoStation) {
    GameEvent event;
    event.type = type;
    event.atMs = now;
    event.stationId = station;
    return event;
}

inline CommandResult rejected(ResultCode code, std::string diagnostic = {}) {
    CommandResult result;
    result.code = code;
    result.diagnostic = std::move(diagnostic);
    return result;
}

inline CommandResult changedWith(EventType type, Millis now) {
    CommandResult result;
    result.changed = true;
    result.events.push_back(eventAt(type, now));
    return result;
}

} // namespace kitchen::core
