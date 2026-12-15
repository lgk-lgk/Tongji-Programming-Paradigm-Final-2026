#include "Core/OrderManager.h"

#include "Core/CoreTypes.h"
#include "Core/RecipeBook.h"

#include <tuple>

namespace kitchen::core {
namespace {

bool earlier(const OrderView& a, const OrderView& b) {
    return std::tie(a.deadlineMs, a.id) < std::tie(b.deadlineMs, b.id);
}

GameEvent orderEvent(EventType type, Millis now, RecipeId recipe, OrderId id = kNoOrder) {
    auto event = eventAt(type, now);
    event.orderId = id;
    event.recipe = recipe;
    return event;
}

} // namespace

bool OrderManager::validateSchedule(const LevelConfig& config) {
    Millis previous = 0;
    for (const auto& order : config.schedule) {
        if (order.spawnMs < previous || order.spawnMs >= config.durationMs ||
            order.lifetimeMs <= 0 || order.lifetimeMs > kNoBoundary - order.spawnMs ||
            !isRecipe(order.recipe)) {
            return false;
        }
        previous = order.spawnMs;
    }
    return true;
}

Millis OrderManager::nextBoundary(const std::vector<ScheduledOrder>& schedule) const {
    auto next = nextScheduleIndex_ < schedule.size() ? schedule[nextScheduleIndex_].spawnMs : kNoBoundary;
    for (const auto& order : active_) {
        next = std::min(next, order.deadlineMs);
    }
    return next;
}

int OrderManager::expireAt(Millis now, std::vector<GameEvent>& events) {
    // Active orders keep generation order, so simultaneous expirations emit in ID order.
    const auto isDue = [now](const OrderView& order) { return order.deadlineMs <= now; };
    for (const auto& order : active_) {
        if (isDue(order)) {
            events.push_back(orderEvent(EventType::OrderExpired, now, order.recipe, order.id));
        }
    }
    const auto firstExpired = std::remove_if(active_.begin(), active_.end(), isDue);
    const auto expired = static_cast<int>(active_.end() - firstExpired);
    active_.erase(firstExpired, active_.end());
    return expired;
}

void OrderManager::spawnAt(const std::vector<ScheduledOrder>& schedule, Millis now,
                          std::vector<GameEvent>& events) {
    while (nextScheduleIndex_ < schedule.size() && schedule[nextScheduleIndex_].spawnMs == now) {
        const auto& next = schedule[nextScheduleIndex_++];
        if (active_.size() >= kMaxActiveOrders) {
            events.push_back(orderEvent(EventType::OrderSkipped, now, next.recipe));
            continue;
        }
        const auto id = nextId_++;
        active_.push_back({id, next.recipe, now, now + next.lifetimeMs, 0});
        events.push_back(orderEvent(EventType::OrderCreated, now, next.recipe, id));
    }
}

std::optional<OrderId> OrderManager::serve(RecipeId recipe) {
    auto match = active_.end();
    for (auto order = active_.begin(); order != active_.end(); ++order) {
        if (order->recipe == recipe && (match == active_.end() || earlier(*order, *match))) {
            match = order;
        }
    }
    if (match == active_.end()) {
        return std::nullopt;
    }
    const auto id = match->id;
    active_.erase(match);
    return id;
}

std::vector<OrderView> OrderManager::snapshot(Millis now) const {
    auto orders = active_;
    for (auto& order : orders) {
        order.remainingMs = std::max<Millis>(0, order.deadlineMs - now);
    }
    std::sort(orders.begin(), orders.end(), earlier);
    return orders;
}

} // namespace kitchen::core
