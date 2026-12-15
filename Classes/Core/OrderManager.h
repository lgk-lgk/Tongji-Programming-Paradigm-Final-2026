#pragma once

#include "Shared/GameContract.h"

#include <cstddef>
#include <optional>

namespace kitchen::core {

class OrderManager {
public:
    static bool validateSchedule(const LevelConfig& config);
    Millis nextBoundary(const std::vector<ScheduledOrder>& schedule) const;
    int expireAt(Millis now, std::vector<GameEvent>& events);
    void spawnAt(const std::vector<ScheduledOrder>& schedule, Millis now,
                 std::vector<GameEvent>& events);
    std::optional<OrderId> serve(RecipeId recipe);
    std::vector<OrderView> snapshot(Millis now) const;

private:
    // Entries are stored in creation order, which is also ascending ID order.
    std::vector<OrderView> active_;
    std::size_t nextScheduleIndex_ = 0;
    OrderId nextId_ = 1;
};

} // namespace kitchen::core
