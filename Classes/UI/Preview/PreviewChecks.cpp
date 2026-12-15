#include "MockGameSession.h"
#include "../../Levels/LevelCatalog.h"
#include "../InputController.h"
#include "../KitchenText.h"

#include <iostream>
#include <queue>
#include <stdexcept>

using namespace kitchen;

namespace {

void expect(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Step {
    Direction direction;
    int dx;
    int dy;
};

const Step steps[] = {
    {Direction::Up, 0, -1}, {Direction::Right, 1, 0},
    {Direction::Down, 0, 1}, {Direction::Left, -1, 0},
};

void approach(IGameSession& session, char tile) {
    const auto state = session.getSnapshot();
    struct Path {
        GridPos pos;
        std::vector<Direction> moves;
    };
    auto visited = state.grid;
    std::queue<Path> work;
    work.push({state.player.pos, {}});
    visited[state.player.pos.y][state.player.pos.x] = '#';
    while (!work.empty()) {
        auto path = work.front();
        work.pop();
        for (const auto& step : steps) {
            const GridPos next{path.pos.x + step.dx, path.pos.y + step.dy};
            if (state.grid[next.y][next.x] == tile) {
                for (auto move : path.moves) {
                    expect(session.movePlayer(move).code == ResultCode::Ok, "walk to station");
                }
                expect(session.movePlayer(step.direction).code == ResultCode::Blocked, "turn towards station");
                expect(session.getSnapshot().player.facingStationId != kNoStation, "facing station id");
                return;
            }
            if (visited[next.y][next.x] == '.') {
                auto moves = path.moves;
                moves.push_back(step.direction);
                work.push({next, moves});
                visited[next.y][next.x] = '#';
            }
        }
    }
    throw std::runtime_error("station unreachable");
}

void checkInput() {
    InputController input;
    input.press(UiKey::W, true);
    input.press(UiKey::E, true);
    input.press(UiKey::E, true);
    const auto commands = input.drain(16);
    expect(commands.size() == 2 && commands[0].direction == Direction::Up &&
           commands[1].action == InputAction::Interact, "press edges and FIFO");
    expect(input.drain(149).empty(), "no early repeat");
    expect(input.drain(1).size() == 1, "repeat at 150ms");
    input.press(UiKey::Right, true);
    expect(input.drain(16).at(0).direction == Direction::Right, "most recent direction");
    const auto repeat = input.drain(950);
    expect(repeat.size() == 1 && repeat[0].direction == Direction::Right, "one repeat after long frame");
    input.release(UiKey::Right);
    expect(input.drain(16).empty(), "reset cadence after most recent key released");
    expect(input.drain(150).at(0).direction == Direction::Up, "fallback direction");
    input.press(UiKey::Escape, true);
    expect(input.drain(10).at(0).action == InputAction::TogglePause, "pause edge");
    input.clearGameplay();
    input.press(UiKey::Escape, false);
    input.press(UiKey::E, true);
    expect(input.drain(1000).empty(), "no input leak through pause change");
    input.clearAll();
    expect(input.drain(1000).empty(), "no repeats after focus loss");
    input.press(UiKey::Escape, false);
    expect(input.drain(10).size() == 1, "pause menu accepts fresh Esc");
}

void checkPresentation() {
    expect(clockText(180000) == "3:00" && clockText(1001) == "0:02" &&
           clockText(1) == "0:01" && clockText(0) == "0:00", "rounded display time");
    Item hand;
    expect(itemText(hand) == "空手", "default ingredient hidden");
    hand.kind = ItemKind::Plate;
    expect(itemText(hand) == "空餐盘", "empty plate");
    hand.plateContents = {{IngredientKind::Chicken, IngredientState::Cooked}};
    expect(itemText(hand) == "餐盘 · 鸡肉", "plate content");
    expect(std::string(preparation(IngredientState::Cooked)) == "切配后加热", "cooked requirement");
    expect(std::string(resultText(ResultCode::NoActiveOrder)) == "没有匹配的有效订单", "failed service feedback");
    GameEvent burned;
    burned.type = EventType::FoodBurnt;
    expect(eventText(burned, {}) == "食材烧焦，请清理", "burnt feedback");
}

void checkLevel(const LevelConfig& level) {
    MockGameSession mock;
    IGameSession& session = mock;
    expect(session.getSnapshot().recipes.size() == 3, "initial recipe table");
    const auto start = session.startLevel(level);
    expect(start.events.size() == 3 && session.getSnapshot().orders.size() == 2, "initial orders");
    expect(session.getSnapshot().stations.size() == 10, "ten workstations");
    for (char tile : std::string("LTCKHDAWSX")) approach(session, tile);
    session.restart();
    approach(session, 'S');
    expect(session.interact().code == ResultCode::EmptyHand, "service with empty hand");
    approach(session, 'D');
    expect(session.interact().code == ResultCode::Ok, "take preview plate");
    approach(session, 'S');
    expect(session.interact().code == ResultCode::IncompleteDish &&
           session.getSnapshot().player.held.kind == ItemKind::Plate &&
           session.getSnapshot().stats.score == 0, "incorrect service preserves plate and score");
    for (char tile : std::string("ALK KATK KAAS")) {
        if (tile == ' ') {
            expect(session.interact().code == ResultCode::Processing, "cannot take ongoing cut");
            const auto before = session.getSnapshot();
            expect(session.pause().code == ResultCode::Ok, "pause");
            expect(!session.update(10000).changed, "pause freezes clocks");
            expect(session.getSnapshot().remainingMs == before.remainingMs &&
                   session.getSnapshot().orders.front().remainingMs == before.orders.front().remainingMs,
                   "pause preserves level and order time");
            expect(session.resume().code == ResultCode::Ok, "resume");
            expect(session.update(kCutMs - 1).events.empty(), "cut at 1999ms");
            expect(session.update(1).events.at(0).type == EventType::ProcessingCompleted, "cut at 2000ms");
        } else {
            approach(session, tile);
            expect(session.interact().code == ResultCode::Ok, "scripted interaction");
        }
    }
    const auto served = session.getSnapshot();
    expect(served.stats.score == 100 && served.stats.servedCount == 1 && served.orders.size() == 1 &&
           served.player.held.kind == ItemKind::None, "salad preview service");
    expect(session.update(level.durationMs).events.back().type == EventType::LevelFinished, "finish");
    const auto end = session.getSnapshot();
    expect(end.phase == GamePhase::Finished && end.stats.expiredCount == 1, "finished and expiry");
    expect(session.interact().code == ResultCode::NotRunning, "no interaction after end");
    expect(session.restart().events.front().type == EventType::LevelRestarted, "restart");
    const auto reset = session.getSnapshot();
    expect(reset.elapsedMs == 0 && reset.stats.score == 0 && reset.orders.size() == 2 &&
           reset.player.pos.x == level.spawn.x && reset.player.pos.y == level.spawn.y, "reset state");
}

}

int main() {
    try {
        checkInput();
        checkPresentation();
        const auto levels = makeLevels();
        expect(levels.size() == 2 && levels[0].schedule.size() == 5 &&
               levels[1].schedule.size() == 7, "level catalogs");
        for (const auto& level : levels) checkLevel(level);
        std::cout << "PASS: keyboard FIFO and repeat, HUD formatting, two ten-station layouts, "
                     "scripted R1 on both maps, timed cutting, pause, expiry, finish, restart\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
