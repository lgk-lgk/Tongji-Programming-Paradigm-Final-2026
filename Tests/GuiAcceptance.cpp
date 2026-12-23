#include "CoreTestSupport.h"
#include "Levels/LevelCatalog.h"
#include "UI/KitchenScene.h"

#include "cocos2d.h"

#include <filesystem>
#include <iostream>

namespace {

using namespace cocos2d;
using namespace kitchen;
using namespace kitchen::test;
using Key = EventKeyboard::KeyCode;

struct Observation {
    IGameSession* live = nullptr;
    CommandResult result;
};

class ObservedSession final : public IGameSession {
public:
    explicit ObservedSession(std::shared_ptr<Observation> observation)
        : observation_(std::move(observation)), real_(createGameSession()) {
        observation_->live = real_.get();
    }

    ~ObservedSession() override {
        if (observation_->live == real_.get()) {
            observation_->live = nullptr;
        }
    }

    CommandResult startLevel(const LevelConfig& level) override { return record(real_->startLevel(level)); }
    CommandResult movePlayer(Direction direction) override { return record(real_->movePlayer(direction)); }
    CommandResult interact() override { return record(real_->interact()); }
    CommandResult update(Millis delta) override { return record(real_->update(delta)); }
    CommandResult pause() override { return record(real_->pause()); }
    CommandResult resume() override { return record(real_->resume()); }
    CommandResult restart() override { return record(real_->restart()); }
    GameSnapshot getSnapshot() const override { return real_->getSnapshot(); }

private:
    CommandResult record(CommandResult result) {
        observation_->result = result;
        return result;
    }

    std::shared_ptr<Observation> observation_;
    std::unique_ptr<IGameSession> real_;
};

bool hasText(Node* node, const std::string& value) {
    if (!node->isVisible()) return false;
    const auto* label = dynamic_cast<Label*>(node);
    if (label && label->getString() == value) return true;
    for (auto* child : node->getChildren()) {
        if (hasText(child, value)) return true;
    }
    return false;
}

void findButtons(Node* node, const std::string& title, std::vector<MenuItem*>& result) {
    if (!node->isVisible()) return;
    if (auto* menu = dynamic_cast<MenuItem*>(node); menu && hasText(menu, title)) {
        result.push_back(menu);
        return;
    }
    for (auto* child : node->getChildren()) {
        findButtons(child, title, result);
    }
}

// Routes reuse the public-API test helpers, with commands going through Cocos
// keyboard listeners and the same scene update used during normal play.
class SceneDriver final : public IGameSession {
public:
    SceneDriver(Scene& scene, Observation& observation) : scene_(scene), observation_(observation) {}

    bool shows(const std::string& title) const { return hasText(&scene_, title); }

    void click(const std::string& title, std::size_t index = 0) {
        std::vector<MenuItem*> buttons;
        findButtons(&scene_, title, buttons);
        if (index >= buttons.size()) {
            throw std::runtime_error("Missing menu action: " + title);
        }
        buttons[index]->activate();
        scene_.update(0);
    }

    CommandResult startLevel(const LevelConfig& level) override {
        if (!shows("选择厨房")) click("开始营业");
        click("进入厨房", level.id == "level1" ? 0 : 1);
        return observation_.result;
    }

    CommandResult movePlayer(Direction direction) override {
        const std::array<Key, 4> keys{Key::KEY_UP_ARROW, Key::KEY_DOWN_ARROW, Key::KEY_LEFT_ARROW, Key::KEY_RIGHT_ARROW};
        return key(keys.at(static_cast<std::size_t>(direction)));
    }

    CommandResult interact() override { return key(Key::KEY_E); }
    CommandResult pause() override { return key(Key::KEY_ESCAPE); }
    CommandResult resume() override { return key(Key::KEY_ESCAPE); }

    CommandResult restart() override {
        click("重新开始");
        return observation_.result;
    }

    CommandResult update(Millis delta) override {
        CommandResult batch;
        while (delta > 0) {
            const auto passed = std::min<Millis>(delta, 500);
            observation_.result = {};
            scene_.update(static_cast<float>(passed) * 0.001f);
            const auto& frame = observation_.result;
            CHECK(frame.code == ResultCode::Ok);
            batch.changed |= frame.changed;
            batch.events.insert(batch.events.end(), frame.events.begin(), frame.events.end());
            delta -= passed;
        }
        return batch;
    }

    GameSnapshot getSnapshot() const override {
        CHECK(observation_.live != nullptr);
        return observation_.live->getSnapshot();
    }

private:
    CommandResult key(Key code) {
        observation_.result = {};
        auto* dispatcher = scene_.getEventDispatcher();
        EventKeyboard down(code, true);
        EventKeyboard up(code, false);
        dispatcher->dispatchEvent(&down);
        dispatcher->dispatchEvent(&up);
        scene_.update(0);
        return observation_.result;
    }

    Scene& scene_;
    Observation& observation_;
};

class AcceptanceApp final : private Application {
public:
    bool applicationDidFinishLaunching() override {
        if (!FileUtils::getInstance()->isFileExist("Fonts/NotoSansCJKsc-Regular.otf")) {
            std::cerr << "Missing bundled font\n";
            return false;
        }
        auto* director = Director::getInstance();
        auto* view = GLViewImpl::createWithRect("Kitchen Rush | GUI acceptance", Rect(0, 0, 1120, 630), 1, true);
        if (!view) return false;
        director->setOpenGLView(view);
        director->setDisplayStats(false);
        director->setAnimationInterval(1.0 / 60.0);
        view->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);

        std::filesystem::create_directories("gui-evidence");
        const auto path = std::filesystem::absolute("gui-evidence").generic_u8string();
        FileUtils::getInstance()->setWritablePath(path + "/");
        scene_ = makeKitchenScene([observation = observation_] {
            return std::make_unique<ObservedSession>(observation);
        });
        if (!scene_) return false;
        director->runWithScene(scene_);
        director->getScheduler()->schedule([this](float) { tick(); }, this, 0, false, "gui-acceptance");
        return true;
    }

    void applicationDidEnterBackground() override {}
    void applicationWillEnterForeground() override {}

    int status() const { return status_; }

private:
    void finish(int status) {
        status_ = status;
        auto* director = Director::getInstance();
        director->getScheduler()->unschedule("gui-acceptance", this);
        director->end();
    }

    void tick() {
        if (capturing_ || !scene_->isRunning()) return;
        scene_->unscheduleUpdate();
        SceneDriver game(*scene_, *observation_);
        try {
            const auto filename = step(game);
            if (filename.empty()) {
                finish(0);
                return;
            }
            capturing_ = true;
            utils::captureScreen([this](bool success, const std::string& file) {
                if (!success) {
                    std::cerr << "Could not save rendered frame " << file << '\n';
                    finish(1);
                    return;
                }
                std::cout << "Rendered " << file << '\n';
                capturing_ = false;
            }, filename);
        } catch (const std::exception& e) {
            std::cerr << "GUI acceptance stage " << stage_ << ": " << e.what() << '\n';
            finish(1);
        }
    }

    std::string step(SceneDriver& game) {
        switch (stage_++) {
        case 0:
            CHECK(game.shows("今晚不打烊"));
            game.click("操作说明");
            CHECK(game.shows("操作说明"));
            CHECK(game.shows("田园沙拉") && game.shows("香煎鸡排") && game.shows("鸡肉能量碗"));
            game.click("返回主菜单");
            return "01-main-menu.png";
        case 1:
            game.click("开始营业");
            CHECK(game.shows("街角小馆") && game.shows("深夜食堂"));
            return "02-level-selection.png";
        case 2: {
            CHECK(game.startLevel(levels_.at(0)).code == ResultCode::Ok);
            const auto opening = game.getSnapshot();
            CHECK(opening.grid == levelOne().grid && opening.orders.size() == 2);
            CHECK(game.movePlayer(Direction::Up).code == ResultCode::Ok);
            CHECK(same(game.getSnapshot().player.pos, {4, 3}));
            use(game, StationKind::PlateSupply);
            CHECK(game.shows("空餐盘"));
            const auto rejected = interactAt(game, StationKind::Serving);
            expectRejected(rejected, ResultCode::IncompleteDish);
            CHECK(game.shows("菜品不完整或配方不符") && game.getSnapshot().stats.score == 0);
            use(game, StationKind::Trash);
            makeSalad(game, kMoveRepeatMs);
            serve(game, RecipeId::R1, 100, kMoveRepeatMs);
            CHECK(game.shows("100 / 240") && game.shows("田园沙拉已出餐  +100"));
            CHECK(game.getSnapshot().orders.size() == 1);
            std::cout << "level1 R1 served for 100; wrong plate rejected with visible feedback\n";
            return "03-salad-served.png";
        }
        case 3: {
            placeEmptyPlate(game);
            chop(game, StationKind::ChickenSupply);
            use(game, StationKind::Heating);
            game.update(2000);
            CHECK(game.shows("加热中"));
            expectRejected(game.interact(), ResultCode::Processing);
            CHECK(game.shows("加工尚未完成"));
            return "04-heating-progress.png";
        }
        case 4: {
            CHECK(game.pause().code == ResultCode::Ok);
            const auto paused = game.getSnapshot();
            game.update(10000);
            const auto after = game.getSnapshot();
            CHECK(game.shows("营业已暂停") && game.shows("加热中"));
            CHECK(after.phase == GamePhase::Paused && after.remainingMs == paused.remainingMs);
            CHECK(after.orders.front().remainingMs == paused.orders.front().remainingMs);
            CHECK(station(after, StationKind::Heating).processElapsedMs == 2000);
            return "05-paused-timers.png";
        }
        case 5: {
            game.click("继续营业");
            CHECK(game.getSnapshot().phase == GamePhase::Running);
            game.update(3000);
            CHECK(game.shows("趁热 0:04"));
            use(game, StationKind::Heating);
            use(game, StationKind::Plating);
            use(game, StationKind::Plating);
            serve(game, RecipeId::R2, 140, kMoveRepeatMs);
            chop(game, StationKind::ChickenSupply);
            use(game, StationKind::Heating);
            game.update(9000);
            CHECK(game.shows("烧焦") && game.shows("食材烧焦，请清理"));
            CHECK(game.getSnapshot().stats.score == 240);
            return "06-burnt-chicken.png";
        }
        case 6: {
            use(game, StationKind::Heating);
            CHECK(game.shows("鸡肉 · 烧焦"));
            use(game, StationKind::Trash);
            CHECK(game.shows("已清理物品") && game.shows("空手"));
            game.update(120000 - game.getSnapshot().elapsedMs);
            CHECK(game.shows("田园沙拉订单超时"));
            CHECK(game.getSnapshot().stats.expiredCount == 1);
            return "07-expired-order.png";
        }
        case 7:
            game.update(game.getSnapshot().remainingMs);
            CHECK(game.shows("营业达标") && game.shows("得分 240  /  目标 240"));
            std::cout << "level1 finished score=240\n";
            return "08-level-one-results.png";
        case 8: {
            CHECK(game.restart().code == ResultCode::Ok);
            const auto reset = game.getSnapshot();
            CHECK(reset.elapsedMs == 0 && reset.stats.score == 0 && reset.orders.size() == 2);
            CHECK(game.pause().code == ResultCode::Ok);
            game.click("返回主菜单");
            CHECK(game.shows("今晚不打烊") && observation_->live == nullptr);
            CHECK(game.startLevel(levels_.at(1)).code == ResultCode::Ok);
            CHECK(game.getSnapshot().grid == levelTwo().grid);
            // Return a partial plate after a refused delivery and finish the same salad.
            placeEmptyPlate(game);
            chop(game, StationKind::LettuceSupply);
            use(game, StationKind::Plating);
            use(game, StationKind::Plating);
            expectRejected(interactAt(game, StationKind::Serving), ResultCode::IncompleteDish);
            CHECK(game.shows("先放回装盘台，再加\n切配番茄 或 熟鸡肉"));
            use(game, StationKind::Plating);
            chop(game, StationKind::TomatoSupply);
            use(game, StationKind::Plating);
            CHECK(game.shows("生菜+番茄"));
            use(game, StationKind::Plating);
            serve(game, RecipeId::R1, 100, kMoveRepeatMs);
            CHECK(game.pause().code == ResultCode::Ok);
            CHECK(game.restart().code == ResultCode::Ok);
            makeChickenPlate(game, true, kMoveRepeatMs);
            serve(game, RecipeId::R3, 180, kMoveRepeatMs);
            CHECK(game.shows("180 / 420") && game.shows("鸡肉能量碗已出餐  +180"));
            return "09-energy-bowl-served.png";
        }
        case 9:
            makeSalad(game, kMoveRepeatMs);
            serve(game, RecipeId::R1, 100, kMoveRepeatMs);
            makeChickenPlate(game, false, kMoveRepeatMs);
            game.update(30000 - game.getSnapshot().elapsedMs);
            serve(game, RecipeId::R2, 140, kMoveRepeatMs);
            game.update(game.getSnapshot().remainingMs);
            CHECK(game.shows("营业达标") && game.shows("得分 420  /  目标 420"));
            std::cout << "level2 finished score=420\n";
            return "10-level-two-results.png";
        case 10: {
            game.click("选择关卡");
            CHECK(game.shows("选择厨房"));
            game.click("连击奖励 关");
            CHECK(game.shows("连击奖励 开"));
            CHECK(game.startLevel(levels_.at(0)).code == ResultCode::Ok);
            CHECK(game.getSnapshot().stats.comboEnabled && game.shows("连击奖励已开启"));
            makeSalad(game, kMoveRepeatMs);
            const auto first = interactAt(game, StationKind::Serving, kMoveRepeatMs);
            CHECK(first.code == ResultCode::Ok && first.events.size() == 2);
            CHECK(first.events[0].scoreDelta == 100 && first.events[0].comboCount == 1);
            makeChickenPlate(game, false, kMoveRepeatMs);
            const auto second = interactAt(game, StationKind::Serving, kMoveRepeatMs);
            CHECK(second.code == ResultCode::Ok && second.events.size() == 2);
            CHECK(second.events[0].scoreDelta == 160 && second.events[0].comboCount == 2);
            CHECK(game.shows("260 / 240") && game.shows("连击 2  +20  余时 0:30"));
            std::cout << "optional combo enabled: R1 100 + R2 160 = 260\n";
            return "11-optional-combo.png";
        }
        default:
            CHECK(game.pause().code == ResultCode::Ok);
            game.click("返回主菜单");
            CHECK(game.shows("今晚不打烊") && observation_->live == nullptr);
            return {};
        }
    }

    std::shared_ptr<Observation> observation_ = std::make_shared<Observation>();
    const std::vector<LevelConfig> levels_ = makeLevels();
    Scene* scene_ = nullptr;
    int stage_ = 0;
    int status_ = 1;
    bool capturing_ = false;
};

} // namespace

int main() {
    AcceptanceApp app;
    Application::getInstance()->run();
    return app.status();
}
