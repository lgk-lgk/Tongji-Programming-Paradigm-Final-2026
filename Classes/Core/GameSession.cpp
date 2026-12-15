#include "Shared/GameContract.h"

#include "Core/CoreTypes.h"
#include "Core/GridMap.h"
#include "Core/OrderManager.h"
#include "Core/Player.h"
#include "Core/RecipeBook.h"
#include "Core/Workstation.h"

namespace kitchen {
namespace {

using namespace core;

class GameSession final : public IGameSession {
public:
    CommandResult startLevel(const LevelConfig& config) override {
        if (config.id.empty() || config.name.empty() || !offset(config.spawnFacing) ||
            config.durationMs <= 0 || config.targetScore <= 0) {
            return rejected(ResultCode::InvalidLevel, "Invalid level identity, facing, duration or target.");
        }
        if (!OrderManager::validateSchedule(config)) {
            return rejected(ResultCode::InvalidLevel, "Invalid or unsorted order schedule.");
        }
        std::string diagnostic;
        auto candidate = GridMap::load(config.grid, config.spawn, diagnostic);
        if (!candidate) {
            return rejected(ResultCode::InvalidLevel, std::move(diagnostic));
        }
        return begin(config, std::move(*candidate), EventType::LevelStarted);
    }

    CommandResult movePlayer(Direction direction) override {
        if (phase_ != GamePhase::Running) {
            return rejected(gameplayError());
        }

        const auto delta = offset(direction);
        if (!delta) {
            return rejected(ResultCode::InvalidDirection);
        }
        const auto destination = add(player_.position(), *delta);
        const bool turned = player_.face(direction);
        if (!map_.isFloor(destination)) {
            auto result = rejected(ResultCode::Blocked);
            result.changed = turned;
            return result;
        }

        player_.walkTo(destination);
        return changedWith(EventType::PlayerMoved, elapsed_);
    }

    CommandResult interact() override {
        if (phase_ != GamePhase::Running) {
            return rejected(gameplayError());
        }
        const auto id = facingStation();
        if (id == kNoStation) {
            return rejected(ResultCode::NoStation);
        }

        CommandResult result;
        InteractionContext context{elapsed_, orders_, stats_, result.events};
        result.code = stations_[id - 1]->interact(player_, context);
        result.changed = result.code == ResultCode::Ok;
        if (stats_.comboEnabled && map_.stations()[id - 1].kind == StationKind::Serving) {
            applyCombo(result);
        }
        return result;
    }

    CommandResult update(Millis deltaMs) override {
        if (deltaMs < 0) {
            return rejected(ResultCode::InvalidDelta);
        }
        if (phase_ != GamePhase::Running || deltaMs == 0) {
            return {};
        }

        CommandResult result;
        result.changed = true;
        const Millis end = elapsed_ + std::min(deltaMs, level_->durationMs - elapsed_);
        while (elapsed_ < end) {
            Millis next = std::min({end, orders_.nextBoundary(level_->schedule), comboDeadline()});
            for (const auto& station : stations_) {
                next = std::min(next, station->nextBoundary());
            }
            elapsed_ = next;
            if (elapsed_ == level_->durationMs) {
                phase_ = GamePhase::Finished;
                result.events.push_back(eventAt(EventType::LevelFinished, elapsed_));
                break;
            }

            const auto firstExpiry = result.events.end() - result.events.begin();
            const int expired = orders_.expireAt(elapsed_, result.events);
            incrementStat(stats_.expiredCount, expired);
            if (expired > 0 && resetCombo()) {
                result.events.insert(result.events.begin() + firstExpiry + 1, comboEvent());
            }
            for (auto& station : stations_) {
                station->advanceTo(elapsed_, result.events);
            }
            if (elapsed_ == comboDeadline() && resetCombo()) {
                result.events.push_back(comboEvent());
            }
            orders_.spawnAt(level_->schedule, elapsed_, result.events);
        }
        return result;
    }

    CommandResult pause() override {
        if (phase_ != GamePhase::Running) {
            return rejected(gameplayError());
        }
        phase_ = GamePhase::Paused;
        return changedWith(EventType::LevelPaused, elapsed_);
    }

    CommandResult resume() override {
        if (phase_ != GamePhase::Paused) {
            return rejected(level_ ? ResultCode::NotPaused : ResultCode::NoLevel);
        }
        phase_ = GamePhase::Running;
        return changedWith(EventType::LevelResumed, elapsed_);
    }

    CommandResult restart() override {
        if (!level_) {
            return rejected(ResultCode::NoLevel);
        }
        return begin(*level_, map_, EventType::LevelRestarted);
    }

    GameSnapshot getSnapshot() const override {
        GameSnapshot snapshot;
        snapshot.recipes = recipes();
        if (!level_) {
            return snapshot;
        }

        snapshot.phase = phase_;
        snapshot.levelId = level_->id;
        snapshot.levelName = level_->name;
        snapshot.grid = map_.grid();
        snapshot.elapsedMs = elapsed_;
        snapshot.remainingMs = level_->durationMs - elapsed_;
        snapshot.player = {player_.position(), player_.facing(), player_.held(), facingStation()};
        snapshot.stations.reserve(stations_.size());
        for (const auto& station : stations_) {
            snapshot.stations.push_back(station->snapshot(elapsed_));
        }
        snapshot.orders = orders_.snapshot(elapsed_);
        snapshot.stats = stats_;
        if (stats_.comboCount > 0) {
            snapshot.stats.comboRemainingMs = std::max<Millis>(0, kComboWindowMs - (elapsed_ - comboServedAt_));
        }
        snapshot.stats.targetReached = stats_.score >= stats_.targetScore;
        return snapshot;
    }

private:
    Millis comboDeadline() const {
        return stats_.comboCount == 0 ? kNoBoundary : boundaryAfter(comboServedAt_, kComboWindowMs + 1);
    }

    bool resetCombo() {
        if (stats_.comboCount == 0) {
            return false;
        }
        stats_.comboCount = 0;
        stats_.lastComboBonus = 0;
        comboServedAt_ = 0;
        return true;
    }

    GameEvent comboEvent() const {
        auto event = eventAt(EventType::ComboChanged, elapsed_);
        event.comboCount = stats_.comboCount;
        event.comboBonus = stats_.lastComboBonus;
        return event;
    }

    void applyCombo(CommandResult& result) {
        if (result.code != ResultCode::Ok) {
            if (resetCombo()) {
                result.changed = true;
                result.events.push_back(comboEvent());
            }
            return;
        }

        incrementStat(stats_.comboCount);
        constexpr int bonusByStreak[] = {0, 0, 20, 40};
        const int bonus = bonusByStreak[std::min(stats_.comboCount, 3)];
        stats_.lastComboBonus = bonus;
        comboServedAt_ = elapsed_;
        incrementStat(stats_.score, bonus);

        auto& served = result.events.front();
        served.scoreDelta += bonus;
        served.comboCount = stats_.comboCount;
        served.comboBonus = bonus;
        result.events.push_back(comboEvent());
    }

    CommandResult begin(LevelConfig level, GridMap map, EventType event) {
        std::vector<std::unique_ptr<Workstation>> stations;
        stations.reserve(map.stations().size());
        for (const auto& placement : map.stations()) {
            stations.push_back(makeWorkstation(placement));
        }
        auto result = changedWith(event, 0);
        OrderManager orders;
        orders.spawnAt(level.schedule, 0, result.events);

        level_ = std::move(level);
        map_ = std::move(map);
        stations_ = std::move(stations);
        orders_ = std::move(orders);
        player_ = Player(level_->spawn, level_->spawnFacing);
        stats_ = {};
        stats_.targetScore = level_->targetScore;
        stats_.comboEnabled = level_->comboEnabled;
        comboServedAt_ = 0;
        elapsed_ = 0;
        phase_ = GamePhase::Running;
        return result;
    }

    ResultCode gameplayError() const {
        return level_ ? ResultCode::NotRunning : ResultCode::NoLevel;
    }

    StationId facingStation() const {
        return map_.stationAt(add(player_.position(), *offset(player_.facing())));
    }

    std::optional<LevelConfig> level_;
    GridMap map_;
    std::vector<std::unique_ptr<Workstation>> stations_;
    Player player_;
    OrderManager orders_;
    GameStats stats_;
    Millis comboServedAt_ = 0;
    Millis elapsed_ = 0;
    GamePhase phase_ = GamePhase::NotStarted;
};

} // namespace

std::unique_ptr<IGameSession> createGameSession() {
    return std::make_unique<GameSession>();
}

} // namespace kitchen
