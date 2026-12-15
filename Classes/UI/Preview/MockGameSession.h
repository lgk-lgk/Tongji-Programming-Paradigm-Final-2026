#pragma once

#include "GameContract.h"

namespace kitchen {

class MockGameSession final : public IGameSession {
public:
    MockGameSession();
    CommandResult startLevel(const LevelConfig& config) override;
    CommandResult movePlayer(Direction direction) override;
    CommandResult interact() override;
    CommandResult update(Millis deltaMs) override;
    CommandResult pause() override;
    CommandResult resume() override;
    CommandResult restart() override;
    GameSnapshot getSnapshot() const override;

private:
    CommandResult reset(EventType event);
    void refreshFacing();

    LevelConfig level_;
    GameSnapshot state_;
    std::size_t step_ = 0;
    StationId cuttingId_ = kNoStation;
    Millis cuttingSince_ = 0;
};

}
