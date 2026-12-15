#include "KitchenScene.h"
#include "InputController.h"
#include "KitchenText.h"
#include "../Levels/LevelCatalog.h"

#include "cocos2d.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <utility>

namespace kitchen {
namespace {

using namespace cocos2d;

const Color4F ink(0.11f, 0.10f, 0.15f, 1);
const Color4F panel(0.18f, 0.15f, 0.20f, 1);
const Color4F text(1, 0.94f, 0.84f, 1);
const Color4F muted(0.81f, 0.74f, 0.68f, 1);
const Color4F coral(0.99f, 0.49f, 0.39f, 1);
const Color4F gold(1, 0.77f, 0.42f, 1);
const Color4F mint(0.60f, 0.84f, 0.66f, 1);

void box(DrawNode* draw, float x, float y, float w, float h, const Color4F& color) {
    draw->drawSolidRect({x, y}, {x + w, y + h}, color);
}

void dot(DrawNode* draw, Vec2 at, float r, const Color4F& color) {
    draw->drawSolidCircle(at, r, 0, 24, 1, 1, color);
}

Label* label(Node* parent, const std::string& value, float size, Vec2 at,
             const Color4F& color = text, float anchorX = 0) {
    constexpr auto font = "Fonts/NotoSansCJKsc-Regular.otf";
    auto* node = FileUtils::getInstance()->isFileExist(font) ? Label::createWithTTF(value, font, size) : nullptr;
    if (!node) {
        node = Label::createWithSystemFont(value, "Microsoft YaHei", size);
    }
    node->setAnchorPoint({anchorX, 0.5f});
    node->setPosition(at);
    node->setTextColor(Color4B(color));
    parent->addChild(node);
    return node;
}

void change(Label* node, const std::string& value) {
    if (node->getString() != value) node->setString(value);
}

void button(Node* parent, const char* title, Vec2 center, float w,
            const std::function<void()>& action, bool primary = false) {
    auto face = [&](Color4F fill) {
        auto* node = DrawNode::create();
        node->setContentSize({w, 42});
        box(node, 0, 0, w, 42, fill);
        label(node, title, 18, {w / 2, 21}, primary ? ink : text, 0.5f);
        return node;
    };
    auto* item = MenuItemSprite::create(face(primary ? gold : panel),
                                        face(primary ? coral : Color4F(0.30f, 0.24f, 0.28f, 1)),
                                        [action](Ref*) { action(); });
    auto* menu = Menu::create(item, nullptr);
    menu->setPosition(center);
    parent->addChild(menu, 2);
}

bool translate(EventKeyboard::KeyCode code, UiKey& mapped) {
    using Key = EventKeyboard::KeyCode;
    switch (code) {
    case Key::KEY_W: mapped = UiKey::W; break;
    case Key::KEY_A: mapped = UiKey::A; break;
    case Key::KEY_S: mapped = UiKey::S; break;
    case Key::KEY_D: mapped = UiKey::D; break;
    case Key::KEY_UP_ARROW: mapped = UiKey::Up; break;
    case Key::KEY_DOWN_ARROW: mapped = UiKey::Down; break;
    case Key::KEY_LEFT_ARROW: mapped = UiKey::Left; break;
    case Key::KEY_RIGHT_ARROW: mapped = UiKey::Right; break;
    case Key::KEY_E: mapped = UiKey::E; break;
    case Key::KEY_ESCAPE: mapped = UiKey::Escape; break;
    default: return false;
    }
    return true;
}

Vec2 facingVector(Direction direction) {
    switch (direction) {
    case Direction::Down: return {0, -1};
    case Direction::Left: return {-1, 0};
    case Direction::Right: return {1, 0};
    default: return {0, 1};
    }
}

void food(DrawNode* draw, Vec2 at, const Ingredient& value, float scale = 1) {
    Color4F color = mint;
    if (value.kind == IngredientKind::Tomato) color = coral;
    if (value.kind == IngredientKind::Chicken) color = gold;
    if (value.state == IngredientState::Burnt) color = Color4F(0.28f, 0.20f, 0.20f, 1);
    if (value.state == IngredientState::Cooked) color = Color4F(0.86f, 0.52f, 0.25f, 1);
    if (value.state == IngredientState::Chopped) {
        box(draw, at.x - 8 * scale, at.y - 3 * scale, 7 * scale, 7 * scale, color);
        box(draw, at.x + 2 * scale, at.y - 5 * scale, 7 * scale, 7 * scale, color);
    } else {
        dot(draw, at, 8 * scale, color);
        box(draw, at.x - 2 * scale, at.y + 5 * scale, 4 * scale, 4 * scale, muted);
    }
}

void item(DrawNode* draw, Vec2 at, const Item& value) {
    if (value.kind == ItemKind::Ingredient) food(draw, at, value.ingredient);
    if (value.kind != ItemKind::Plate) return;
    dot(draw, at, 11, text);
    dot(draw, at, 8, Color4F(0.81f, 0.72f, 0.58f, 1));
    for (std::size_t i = 0; i < value.plateContents.size(); ++i) {
        food(draw, at + Vec2(-4 + 8 * static_cast<float>(i), 0), value.plateContents[i], 0.53f);
    }
}

const char* processText(const StationView& station) {
    switch (station.process) {
    case ProcessState::Cutting: return "切配中";
    case ProcessState::Heating: return "加热中";
    case ProcessState::Ready: return "可取走";
    case ProcessState::Burnt: return "烧焦";
    default: return station.item.kind == ItemKind::None ? "空闲" : "有物品";
    }
}

class KitchenScene final : public Scene {
public:
    bool setup(SessionFactory factory, bool preview) {
        if (!Scene::init()) return false;
        factory_ = std::move(factory);
        preview_ = preview;
        showMenu();
        return true;
    }

    void onEnter() override {
        Scene::onEnter();
        auto* keys = EventListenerKeyboard::create();
        keys->onKeyPressed = [this](EventKeyboard::KeyCode key, Event*) {
            UiKey mapped;
            if (session_ && state_.phase != GamePhase::Finished && translate(key, mapped)) {
                input_.press(mapped, state_.phase == GamePhase::Running);
            }
        };
        keys->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
            UiKey mapped;
            if (translate(key, mapped)) input_.release(mapped);
        };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(keys, this);
        auto* focus = EventListenerCustom::create(GLViewImpl::EVENT_WINDOW_UNFOCUSED,
            [this](EventCustom*) { clearInput(true); });
        _eventDispatcher->addEventListenerWithSceneGraphPriority(focus, this);
        scheduleUpdate();
    }

    void onExit() override {
        unscheduleUpdate();
        _eventDispatcher->removeEventListenersForTarget(this);
        clearInput(true);
        Scene::onExit();
    }

    void update(float seconds) override {
        if (navigation_) {
            auto action = std::move(navigation_);
            navigation_ = nullptr;
            action();
            return;
        }
        if (!session_) return;
        const bool running = state_.phase == GamePhase::Running;
        if (running && !feedback_.empty()) {
            messageSeconds_ -= seconds;
            if (messageSeconds_ <= 0) {
                feedback_.pop_front();
                messageSeconds_ = 1.15f;
            }
        }
        blockedSeconds_ = std::max(0.f, blockedSeconds_ - seconds);
        if (running) {
            const double elapsed = seconds * 1000.0 + fractionalMs_;
            const auto wholeMs = static_cast<Millis>(elapsed);
            fractionalMs_ = elapsed - static_cast<double>(wholeMs);
            consume(session_->update(wholeMs));
        }

        if (state_.phase == GamePhase::Finished) {
            clearInput();
        } else {
            for (const auto& command : input_.drain(seconds * 1000.0)) {
                if (command.action == InputAction::TogglePause) {
                    togglePause();
                    break;
                }
                if (state_.phase != GamePhase::Running) break;
                consume(command.action == InputAction::Move ?
                        session_->movePlayer(command.direction) : session_->interact());
            }
        }
        render(seconds);
        if (state_.phase == GamePhase::Finished && !overlay_) showOverlay();
    }

private:
    struct OrderCard {
        Node* root = nullptr;
        DrawNode* ingredients = nullptr;
        Label* name = nullptr;
        Label* time = nullptr;
        Label* requirements = nullptr;
    };

    void navigate(const std::function<void()>& action) { navigation_ = action; }

    void clearInput(bool all = false) {
        if (all) input_.clearAll();
        else input_.clearGameplay();
        fractionalMs_ = 0;
    }

    void page() {
        if (screen_) screen_->removeFromParent();
        screen_ = Node::create();
        addChild(screen_);
        overlay_ = nullptr;
        auto* backdrop = DrawNode::create();
        box(backdrop, 0, 0, 1280, 720, ink);
        screen_->addChild(backdrop);
        if (preview_) label(screen_, "Mock 界面预览", 15, {1240, 700}, gold, 1);
    }

    void leave() {
        session_.reset();
        clearInput(true);
        feedback_.clear();
    }

    void showMenu() {
        leave();
        page();
        auto* shop = DrawNode::create();
        box(shop, 650, 110, 580, 490, panel);
        box(shop, 720, 250, 440, 275, Color4F(0.25f, 0.20f, 0.25f, 1));
        box(shop, 753, 292, 160, 169, Color4F(0.29f, 0.36f, 0.42f, 1));
        box(shop, 967, 292, 160, 169, Color4F(0.36f, 0.33f, 0.43f, 1));
        dot(shop, {869, 421}, 15, gold);
        for (int stripe = 0; stripe < 8; ++stripe) {
            box(shop, 688 + stripe * 63, 461, 63, 66, stripe % 2 ? text : coral);
        }
        box(shop, 682, 273, 512, 16, gold);
        box(shop, 758, 294, 146, 15, coral);
        box(shop, 975, 294, 146, 15, coral);
        food(shop, {801, 332}, {IngredientKind::Lettuce, IngredientState::Raw}, 2);
        food(shop, {851, 332}, {IngredientKind::Tomato, IngredientState::Raw}, 2);
        dot(shop, {1044, 337}, 26, text);
        dot(shop, {1044, 337}, 18, gold);
        screen_->addChild(shop);
        label(screen_, "KITCHEN RUSH", 20, {72, 524}, gold);
        label(screen_, "今晚不打烊", 63, {68, 441});
        label(screen_, "接单、备菜、把最后一餐送出厨房。", 23, {72, 361}, muted);
        button(screen_, "开始营业", {182, 277}, 220, [this] { navigate([this] { showLevels(); }); }, true);
        button(screen_, "操作说明", {182, 220}, 220, [this] { navigate([this] { showHelp(); }); });
        button(screen_, "退出", {182, 163}, 220, [] { Director::getInstance()->end(); });
    }

    void showHelp() {
        page();
        label(screen_, "操作说明", 48, {72, 588});
        label(screen_, "WASD / 方向键　　移动和转向", 28, {72, 473}, gold);
        label(screen_, "E　　与面前高亮的工位交互", 28, {72, 418});
        label(screen_, "Esc　　暂停或继续", 28, {72, 363});
        label(screen_, "取料 → 加工 → 装盘 → 出餐", 27, {72, 271}, gold);
        label(screen_, "一次只能拿一件物品。看准订单剩余时间，鸡肉熟后及时离火。", 23, {72, 218}, muted);
        if (preview_) label(screen_, "Mock 体验从放置空盘开始，再分别切配生菜和番茄。", 18, {72, 178}, gold);
        button(screen_, "返回主菜单", {178, 126}, 212, [this] { navigate([this] { showMenu(); }); });
    }

    void showLevels() {
        leave();
        page();
        auto* cards = DrawNode::create();
        screen_->addChild(cards);
        label(screen_, "选择厨房", 50, {72, 590});
        for (std::size_t i = 0; i < levels_.size(); ++i) {
            const float x = 72 + 590 * static_cast<float>(i);
            const auto& level = levels_[i];
            box(cards, x, 202, 546, 314, panel);
            box(cards, x, 508, 546, 8, i == 0 ? gold : coral);
            label(screen_, level.name, 36, {x + 36, 450});
            label(screen_, i == 0 ? "开放式厨房，熟悉备菜动线" : "工位分散，安排好并行加工", 22, {x + 36, 392}, muted);
            label(screen_, "目标 " + std::to_string(level.targetScore) + " 分　 ·　 " +
                  clockText(level.durationMs), 25, {x + 36, 330}, gold);
            button(screen_, "进入厨房", {x + 146, 256}, 220, [this, i] { navigate([this, i] { begin(i); }); }, true);
        }
        selectionError_ = label(screen_, "", 18, {292, 129}, coral);
        button(screen_, "返回主菜单", {175, 129}, 206, [this] { navigate([this] { showMenu(); }); });
        if (!preview_) {
            button(screen_, comboEnabled_ ? "连击奖励 开" : "连击奖励 关", {1100, 129}, 236, [this] {
                navigate([this] {
                    comboEnabled_ = !comboEnabled_;
                    showLevels();
                });
            });
        }
    }

    void begin(std::size_t index) {
        auto session = factory_();
        auto level = levels_[index];
        level.comboEnabled = comboEnabled_;
        const auto result = session->startLevel(level);
        if (result.code != ResultCode::Ok) {
            change(selectionError_, resultText(result.code));
            if (!result.diagnostic.empty()) log("Kitchen Rush: %s", result.diagnostic.c_str());
            return;
        }
        session_ = std::move(session);
        state_ = session_->getSnapshot();
        showBoard();
        consume(result);
        render(0);
    }

    void showBoard() {
        clearInput(true);
        page();
        auto* layout = DrawNode::create();
        screen_->addChild(layout);
        box(layout, 28, 80, 836, 471, panel);
        box(layout, 884, 80, 368, 471, panel);
        box(layout, 885, 574, 367, 109, panel);
        label(screen_, state_.levelName, 22, {907, 659}, gold);
        label(screen_, "剩余时间", 15, {907, 622}, muted);
        label(screen_, "得分 / 目标", 15, {1082, 622}, muted);
        timer_ = label(screen_, "", 28, {906, 596});
        score_ = label(screen_, "", 25, {1082, 596});
        for (std::size_t i = 0; i < orders_.size(); ++i) {
            auto& card = orders_[i];
            auto* root = DrawNode::create();
            root->setPosition({28 + 284 * static_cast<float>(i), 574});
            screen_->addChild(root);
            box(root, 0, 0, 264, 109, panel);
            box(root, 0, 104, 264, 5, gold);
            card.root = root;
            card.ingredients = DrawNode::create();
            root->addChild(card.ingredients);
            card.name = label(root, "", 21, {14, 81});
            card.time = label(root, "", 18, {250, 81}, gold, 1);
            card.requirements = label(root, "", 16, {36, 39}, muted);
        }
        board_ = DrawNode::create();
        screen_->addChild(board_);
        tile_ = std::min(72.f, std::min(810.f / static_cast<float>(state_.grid.front().size()),
                                      449.f / static_cast<float>(state_.grid.size())));
        stationLabels_.clear();
        for (const auto& station : state_.stations) {
            const auto at = point(station.pos);
            label(screen_, stationName(station.kind), 14, at + Vec2(0, 19), text, 0.5f);
            stationLabels_.push_back(label(screen_, "", 12, at + Vec2(0, -20), muted, 0.5f));
        }
        playerAt_ = point(state_.player.pos);
        blockedSeconds_ = 0;
        label(screen_, "手持", 16, {906, 513}, muted);
        held_ = label(screen_, "", 25, {906, 475}, text);
        label(screen_, "面向工位", 16, {906, 420}, muted);
        facing_ = label(screen_, "", 23, {906, 387}, text);
        feedbackLabel_ = label(screen_, "", 21, {906, 301}, gold);
        combo_ = label(screen_, "", 17, {906, 253}, mint);
        label(screen_, "在面向工位时按 E", 17, {906, 153}, muted);
        button(screen_, "暂停  Esc", {1151, 116}, 158, [this] { navigate([this] { togglePause(); }); });
        label(screen_, "WASD / 方向键  移动", 16, {28, 42}, muted);
        label(screen_, "E  交互     Esc  暂停", 16, {1252, 42}, muted, 1);
    }

    Vec2 point(GridPos pos) const {
        const auto width = static_cast<float>(state_.grid.front().size());
        const auto height = static_cast<float>(state_.grid.size());
        return {446 + (static_cast<float>(pos.x) + 0.5f - width / 2) * tile_,
                315 + (height / 2 - static_cast<float>(pos.y) - 0.5f) * tile_};
    }

    void render(float dt) {
        change(timer_, clockText(state_.remainingMs));
        change(score_, std::to_string(state_.stats.score) + " / " + std::to_string(state_.stats.targetScore));
        change(held_, itemText(state_.player.held));
        change(feedbackLabel_, feedback_.empty() ? "" : feedback_.front());
        const auto& stats = state_.stats;
        if (stats.comboEnabled && stats.comboCount > 0) {
            change(combo_, "连击 " + std::to_string(stats.comboCount) + "  +" +
                   std::to_string(stats.lastComboBonus) + "  余时 " + clockText(stats.comboRemainingMs));
        } else {
            change(combo_, stats.comboEnabled ? "连击奖励已开启" : "");
        }

        for (std::size_t i = 0; i < orders_.size(); ++i) {
            auto& card = orders_[i];
            card.root->setVisible(i < state_.orders.size() && state_.phase != GamePhase::Finished);
            if (!card.root->isVisible()) continue;
            const auto& order = state_.orders[i];
            const auto* recipe = recipeInfo(state_, order.recipe);
            const bool urgent = order.remainingMs <= 10000;
            card.time->setTextColor(Color4B(urgent ? coral : gold));
            change(card.name, recipe ? recipe->name : "订单");
            change(card.time, (urgent ? "急 " : "") + clockText(order.remainingMs));
            std::string requirements;
            card.ingredients->clear();
            if (recipe) {
                float row = recipe->requirements.size() > 1 ? 49.f : 39.f;
                for (const auto& entry : recipe->requirements) {
                    if (!requirements.empty()) requirements += "\n";
                    requirements += std::string(ingredientName(entry.kind)) + " · " + preparation(entry.state);
                    food(card.ingredients, {21, row}, entry, 0.8f);
                    row -= 20;
                }
            }
            change(card.requirements, requirements);
        }

        board_->clear();
        for (std::size_t y = 0; y < state_.grid.size(); ++y) {
            for (std::size_t x = 0; x < state_.grid[y].size(); ++x) {
                const auto at = point({static_cast<int>(x), static_cast<int>(y)});
                const bool wall = state_.grid[y][x] == '#';
                const Color4F floor = (x + y) % 2 ? Color4F(0.34f, 0.26f, 0.28f, 1) :
                                                  Color4F(0.39f, 0.30f, 0.30f, 1);
                box(board_, at.x - tile_ / 2, at.y - tile_ / 2, tile_ - 1, tile_ - 1,
                    wall ? Color4F(0.26f, 0.20f, 0.27f, 1) : floor);
                if (wall) box(board_, at.x - tile_ / 2, at.y + 15, tile_ - 1, 7, panel);
            }
        }
        if (blockedSeconds_ > 0) {
            const auto impact = point(state_.player.pos) + facingVector(state_.player.facing) * (tile_ / 2);
            dot(board_, impact, 5, coral);
        }
        const char* selected = "没有相邻工位";
        for (std::size_t i = 0; i < state_.stations.size(); ++i) {
            const auto& station = state_.stations[i];
            const auto at = point(station.pos);
            const bool focused = state_.player.facingStationId == station.id;
            if (focused) selected = stationName(station.kind);
            if (focused) box(board_, at.x - 29, at.y - 29, 58, 58, gold);
            box(board_, at.x - 27, at.y - 27, 54, 54, ink);
            if (station.item.kind == ItemKind::None) {
                switch (station.kind) {
                case StationKind::LettuceSupply: food(board_, at + Vec2(0, 2), {IngredientKind::Lettuce, IngredientState::Raw}); break;
                case StationKind::TomatoSupply: food(board_, at + Vec2(0, 2), {IngredientKind::Tomato, IngredientState::Raw}); break;
                case StationKind::ChickenSupply: food(board_, at + Vec2(0, 2), {IngredientKind::Chicken, IngredientState::Raw}); break;
                default: box(board_, at.x - 9, at.y - 2, 18, 8, muted); break;
                }
            } else {
                item(board_, at + Vec2(0, 3), station.item);
            }
            change(stationLabels_[i], station.burnRemainingMs > 0 ?
                   "趁热 " + clockText(station.burnRemainingMs) : processText(station));
            stationLabels_[i]->setTextColor(Color4B(station.process == ProcessState::Burnt ? coral : muted));
            if (station.processTotalMs > 0) {
                const float fraction = station.burnRemainingMs > 0 ?
                    static_cast<float>(station.burnRemainingMs) / static_cast<float>(kBurnAfterCookMs) :
                    static_cast<float>(station.processElapsedMs) / static_cast<float>(station.processTotalMs);
                box(board_, at.x - 19, at.y - 11, 38, 3, panel);
                if (fraction > 0) {
                    box(board_, at.x - 19, at.y - 11, 38 * std::min(1.f, fraction), 3,
                        station.process == ProcessState::Burnt ? coral : (station.burnRemainingMs > 0 ? gold : mint));
                }
            }
        }
        change(facing_, selected);
        const auto target = point(state_.player.pos);
        playerAt_ += (target - playerAt_) * std::min(1.f, dt * 18.f);
        dot(board_, playerAt_ + Vec2(0, -7), 20, ink);
        dot(board_, playerAt_, 17, mint);
        box(board_, playerAt_.x - 12, playerAt_.y - 1, 24, 7, text);
        dot(board_, playerAt_ + Vec2(-7, 6), 6, text);
        dot(board_, playerAt_ + Vec2(7, 6), 6, text);
        const Vec2 front = facingVector(state_.player.facing);
        const Vec2 side(-front.y, front.x);
        board_->drawTriangle(playerAt_ + front * 28, playerAt_ + front * 20 + side * 5,
                             playerAt_ + front * 20 - side * 5, gold);
        item(board_, playerAt_ + Vec2(19, -14), state_.player.held);
    }

    void consume(const CommandResult& result) {
        if (result.changed) state_ = session_->getSnapshot();
        if (result.code == ResultCode::Blocked) blockedSeconds_ = 0.17f;
        const bool failed = result.code != ResultCode::Ok && result.code != ResultCode::Blocked;
        const bool urgent = std::any_of(result.events.begin(), result.events.end(), [](const GameEvent& event) {
            return event.type == EventType::OrderServed || event.type == EventType::OrderExpired ||
                   event.type == EventType::FoodBurnt || event.type == EventType::ItemDiscarded;
        });
        if (failed || urgent) feedback_.clear();
        if (failed) notify(resultText(result.code));
        for (const auto& event : result.events) {
            if (event.type == EventType::LevelStarted || event.type == EventType::LevelRestarted) feedback_.clear();
            notify(eventText(event, state_));
        }
    }

    void notify(const std::string& message) {
        if (message.empty() || (!feedback_.empty() && feedback_.back() == message)) return;
        if (feedback_.size() == 3) feedback_.pop_front();
        if (feedback_.empty()) messageSeconds_ = 2.1f;
        feedback_.push_back(message);
    }

    void togglePause() {
        if (state_.phase == GamePhase::Running) {
            consume(session_->pause());
            showOverlay();
        } else if (state_.phase == GamePhase::Paused) {
            consume(session_->resume());
            overlay_->removeFromParent();
            overlay_ = nullptr;
        }
        clearInput();
    }

    void restart() {
        consume(session_->restart());
        clearInput();
        playerAt_ = point(state_.player.pos);
        blockedSeconds_ = 0;
        overlay_->removeFromParent();
        overlay_ = nullptr;
        render(0);
    }

    void showOverlay() {
        const bool finished = state_.phase == GamePhase::Finished;
        overlay_ = DrawNode::create();
        box(overlay_, 0, 0, 1280, 720, Color4F(0.08f, 0.07f, 0.10f, 0.80f));
        box(overlay_, 343, 157, 594, 406, panel);
        box(overlay_, 343, 556, 594, 7, finished && !state_.stats.targetReached ? coral : gold);
        screen_->addChild(overlay_, 5);
        // Block the underlying pause button while the overlay is visible.
        auto* barrier = EventListenerTouchOneByOne::create();
        barrier->setSwallowTouches(true);
        barrier->onTouchBegan = [](Touch*, Event*) { return true; };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(barrier, overlay_);
        label(overlay_, finished ? (state_.stats.targetReached ? "营业达标" : "营业未达标") : "营业已暂停",
              44, {640, 499}, gold, 0.5f);
        if (finished) {
            label(overlay_, "得分 " + std::to_string(state_.stats.score) + "  /  目标 " +
                  std::to_string(state_.stats.targetScore), 29, {640, 420}, text, 0.5f);
            label(overlay_, "已出餐 " + std::to_string(state_.stats.servedCount) + "　　超时 " +
                  std::to_string(state_.stats.expiredCount), 22, {640, 365}, muted, 0.5f);
            button(overlay_, "重新开始", {640, 299}, 236, [this] { navigate([this] { restart(); }); }, true);
            button(overlay_, "选择关卡", {640, 246}, 236, [this] { navigate([this] { showLevels(); }); });
        } else {
            button(overlay_, "继续营业", {640, 390}, 236, [this] { navigate([this] { togglePause(); }); }, true);
            button(overlay_, "重新开始", {640, 320}, 236, [this] { navigate([this] { restart(); }); });
        }
        button(overlay_, "返回主菜单", {640, 195}, 236, [this] { navigate([this] { showMenu(); }); });
    }

    SessionFactory factory_;
    std::vector<LevelConfig> levels_ = makeLevels();
    std::unique_ptr<IGameSession> session_;
    GameSnapshot state_;
    InputController input_;
    bool preview_ = false;
    bool comboEnabled_ = false;
    double fractionalMs_ = 0;
    float tile_ = 0;
    float messageSeconds_ = 0;
    float blockedSeconds_ = 0;
    std::deque<std::string> feedback_;
    std::function<void()> navigation_;
    Vec2 playerAt_;
    Node* screen_ = nullptr;
    DrawNode* overlay_ = nullptr;
    DrawNode* board_ = nullptr;
    Label* selectionError_ = nullptr;
    Label* timer_ = nullptr;
    Label* score_ = nullptr;
    Label* held_ = nullptr;
    Label* facing_ = nullptr;
    Label* feedbackLabel_ = nullptr;
    Label* combo_ = nullptr;
    std::array<OrderCard, kMaxActiveOrders> orders_;
    std::vector<Label*> stationLabels_;
};

}

Scene* makeKitchenScene(SessionFactory factory, bool preview) {
    auto* scene = new KitchenScene;
    if (scene->setup(std::move(factory), preview)) {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

}
