#pragma once

#include "Core/GridMap.h"
#include "Core/OrderManager.h"
#include "Core/Player.h"

namespace kitchen::core {

struct InteractionContext {
    Millis now;
    OrderManager& orders;
    GameStats& stats;
    std::vector<GameEvent>& events;
};

class Workstation {
public:
    explicit Workstation(StationPlacement placement) : placement_(placement) {}
    virtual ~Workstation() = default;

    virtual ResultCode interact(Player& player, InteractionContext& context) = 0;
    virtual Millis nextBoundary() const;
    virtual void advanceTo(Millis now, std::vector<GameEvent>& events);
    virtual StationView snapshot(Millis now) const;

protected:
    ResultCode giveItem(Player& player, InteractionContext& context);
    ResultCode takeItem(Player& player, InteractionContext& context);
    void emit(EventType type, Millis now, std::vector<GameEvent>& events) const;

    StationPlacement placement_;
    Item item_;
};

std::unique_ptr<Workstation> makeWorkstation(StationPlacement placement);

} // namespace kitchen::core
