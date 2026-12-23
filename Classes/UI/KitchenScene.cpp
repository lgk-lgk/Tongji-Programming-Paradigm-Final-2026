#include "KitchenScene.h"
#include "InputController.h"
#include "KitchenArt.h"
#include "KitchenText.h"
#include "../Levels/LevelCatalog.h"

#include "cocos2d.h"

#include <algorithm>
#include <array>
#include <deque>
#include <utility>

namespace kitchen {
namespace {

using namespace cocos2d;

using art::rgb;

const auto panel = rgb(0x26372f);
const auto border = rgb(0x586959);
const auto text = rgb(0xf7ebd3);
const auto muted = rgb(0xb9c4ae);
const auto coral = rgb(0xf2a089);
const auto gold = rgb(0xf1c282);
const auto mint = rgb(0xb8d4a6);
const auto paperInk = rgb(0x293d35);
const auto paperMuted = rgb(0x5a6451);
const auto paperRed = rgb(0xa14131);
const Vec2 boardCenter(452, 310);

void panelAt(DrawNode* draw, const Rect& bounds) {
    auto shadow = bounds;
    shadow.origin += Vec2(1, -4);
    art::rectangle(draw, shadow, rgb(0x101915, .65f));
    art::rectangle(draw, bounds, panel);
    art::outline(draw, bounds, border);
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

enum class ButtonStyle { Accent, Secondary, Quiet, Paper };

void button(Node* parent, const char* title, Vec2 center, float w,
            const std::function<void()>& action, ButtonStyle style = ButtonStyle::Secondary) {
    const bool accent = style == ButtonStyle::Accent;
    const bool paper = style == ButtonStyle::Paper;
    const bool quiet = style == ButtonStyle::Quiet;
    const auto normal = accent ? gold : (paper ? rgb(0xe6d8b9) : (quiet ? rgb(0x25362e, .14f) : panel));
    const auto pressed = accent ? rgb(0xffd8a0) : (paper ? rgb(0xd9cbaa) : rgb(0x415749));
    const auto stroke = accent ? rgb(0xe6ac69) : (paper ? rgb(0xab9d7c) : border);
    const auto lettering = accent || paper ? paperInk : text;
    constexpr float height = 46;
    auto face = [&](const Color4F& fill, bool active) {
        auto* node = DrawNode::create();
        node->setContentSize({w, height});
        if (!quiet || active) {
            if (accent) art::rectangle(node, {0, 0, w, height}, rgb(0x94673f));
            const float y = accent && !active ? 3.f : 0.f;
            art::rectangle(node, {0, y, w, height - y}, fill);
            art::outline(node, {0, y, w, height - y}, stroke);
        }
        if (accent) {
            label(node, title, 20, {19, 24}, lettering);
            art::rule(node, {w - 35, 24}, {w - 17, 24}, 1.5f, lettering);
            art::rule(node, {w - 22, 29}, {w - 17, 24}, 1.5f, lettering);
            art::rule(node, {w - 22, 19}, {w - 17, 24}, 1.5f, lettering);
        } else {
            label(node, title, 17, {w / 2, 23}, lettering, .5f);
        }
        return node;
    };
    auto* item = MenuItemSprite::create(face(normal, false), face(pressed, true),
                                        [action](Ref*) { action(); });
    auto* menu = Menu::create(item, nullptr);
    menu->setPosition(center);
    parent->addChild(menu, 2);
}

DrawNode* keycap(Node* parent, const char* title, Vec2 center, float width) {
    auto* key = DrawNode::create();
    key->setPosition(center);
    art::rectangle(key, {-width / 2, -13, width, 27}, rgb(0x384c40));
    art::outline(key, {-width / 2, -13, width, 27}, rgb(0x647562));
    art::rule(key, {-width / 2 + 2, -10}, {width / 2 - 2, -10}, 1, rgb(0x202e26));
    label(key, title, 14, {0, 1}, text, .5f);
    parent->addChild(key);
    return key;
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

const char* processText(const StationView& station) {
    switch (station.process) {
    case ProcessState::Cutting: return "切配中";
    case ProcessState::Heating: return "加热中";
    case ProcessState::Ready: return "可取走";
    case ProcessState::Burnt: return "烧焦";
    default: return station.item.kind == ItemKind::None ? "空闲" : "有物品";
    }
}

bool containsFood(const std::vector<Ingredient>& foods, const Ingredient& wanted) {
    return std::any_of(foods.begin(), foods.end(), [&](const Ingredient& food) {
        return food.kind == wanted.kind && food.state == wanted.state;
    });
}

bool fitsOrder(const Item& plate, const RecipeInfo& recipe) {
    return std::all_of(plate.plateContents.begin(), plate.plateContents.end(), [&](const Ingredient& food) {
        return containsFood(recipe.requirements, food);
    });
}

const Item& activePlate(const GameSnapshot& game) {
    if (game.player.held.kind == ItemKind::Plate) return game.player.held;
    for (const auto& station : game.stations) {
        if (station.kind == StationKind::Plating) return station.item;
    }
    return game.player.held;
}

// A single ingredient can fit two live orders. Show both choices until the player commits.
std::string plateHint(const GameSnapshot& game) {
    const auto& plate = activePlate(game);
    const bool carried = game.player.held.kind == ItemKind::Plate;
    if (plate.plateContents.empty()) {
        return carried ? "空盘放到装盘台，按 E 放下" : "按订单取料，切配后装盘";
    }
    std::string choices;
    for (const auto& recipe : game.recipes) {
        const bool live = std::any_of(game.orders.begin(), game.orders.end(),
            [&](const OrderView& order) { return order.recipe == recipe.id; });
        if (!live || !fitsOrder(plate, recipe)) continue;
        if (plate.plateContents.size() == recipe.requirements.size()) {
            return carried ? "到出餐口按 E 交付" : "已装齐，空手按 E 端盘";
        }
        for (const auto& food : recipe.requirements) {
            if (containsFood(plate.plateContents, food)) continue;
            if (!choices.empty()) choices += " 或 ";
            choices += food.state == IngredientState::Cooked ? "熟" : "切配";
            choices += ingredientName(food.kind);
        }
    }
    if (choices.empty()) return "当前没有适合这盘菜的订单";
    return (carried ? "先放回装盘台，再加\n" : "还需加入\n") + choices;
}

std::string nextStep(const GameSnapshot& game) {
    const auto& held = game.player.held;
    if (held.kind == ItemKind::Plate) return plateHint(game);
    if (held.kind == ItemKind::Ingredient) {
        const auto& food = held.ingredient;
        if (food.state == IngredientState::Burnt) return "到垃圾桶按 E 丢弃";
        if (food.state == IngredientState::Raw) return "切配台按 E，等 2 秒再按 E 取";
        if (food.kind == IngredientKind::Chicken && food.state == IngredientState::Chopped)
            return "加热台按 E，5 秒后取走";
        return activePlate(game).kind == ItemKind::Plate ? "到装盘台按 E 加入食材" :
            "先放暂存台，再取空盘放到装盘台";
    }
    for (const auto& station : game.stations) {
        if (station.process == ProcessState::Ready)
            return std::string(stationName(station.kind)) + "已完成，按 E 取走";
        if (station.process == ProcessState::Cutting || station.process == ProcessState::Heating)
            return std::string(stationName(station.kind)) + "加工中，完成后按 E 取走";
    }
    if (activePlate(game).kind != ItemKind::Plate) return "去取盘处按 E 拿空盘";
    return plateHint(game);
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
        DrawNode* details = nullptr;
        Label* name = nullptr;
        Label* time = nullptr;
        Label* requirements = nullptr;
    };

    struct Feedback {
        std::string message;
        Color4F tone;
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
        art::backdrop(screen_);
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
        art::storefront(shop);
        art::rule(shop, {77, 481}, {470, 481}, 1, border);
        art::rule(shop, {77, 481}, {129, 481}, 2, gold);
        screen_->addChild(shop);
        label(screen_, "街角小馆", 20, {889, 568}, rgb(0xe6c38a), .5f);
        label(screen_, "K I T C H E N   R U S H", 18, {77, 509}, gold);
        label(screen_, "今晚不打烊", 77, {72, 415});
        label(screen_, "在打烊前，把客人的餐送上桌。", 22, {77, 345}, muted);
        button(screen_, "开始营业", {207, 261}, 260, [this] { navigate([this] { showLevels(); }); },
               ButtonStyle::Accent);
        button(screen_, "操作说明", {147, 205}, 140, [this] { navigate([this] { showHelp(); }); });
        button(screen_, "退出", {268, 205}, 102, [] { Director::getInstance()->end(); }, ButtonStyle::Quiet);
    }

    void showHelp() {
        page();
        auto* layout = DrawNode::create();
        screen_->addChild(layout);
        label(screen_, "操作说明", 44, {64, 642});
        keycap(screen_, "WASD", {440, 642}, 76);
        label(screen_, "或方向键移动、转向", 18, {491, 642});
        keycap(screen_, "E", {737, 642}, 38);
        label(screen_, "操作面前的工位", 18, {770, 642});
        keycap(screen_, "Esc", {1002, 642}, 54);
        label(screen_, "暂停或继续", 18, {1043, 642});

        label(screen_, "先摆盘", 23, {64, 557}, gold);
        label(screen_, "在取盘处按 E 拿空盘，到装盘台按 E 放下。一次只能拿一件，食材要逐份放进同一个盘。", 20, {177, 557});
        const auto recipe = [&](float x, const char* name, const char* points,
                                const std::array<const char*, 4>& steps) {
            panelAt(layout, {x, 252, 368, 258});
            label(screen_, name, 26, {x + 22, 469}, gold);
            label(screen_, points, 19, {x + 344, 469}, mint, 1);
            art::rule(layout, {x + 22, 438}, {x + 346, 438}, 1, border);
            for (std::size_t i = 0; i < steps.size(); ++i) {
                const float y = 407 - 39 * static_cast<float>(i);
                label(screen_, std::to_string(i + 1), 17, {x + 22, y}, muted);
                label(screen_, steps[i], 19, {x + 49, y});
            }
        };
        recipe(64, "田园沙拉", "100 分", {
            "取生菜，切配台按 E 放下。",
            "等 2 秒按 E 取走，按 E 装盘。",
            "取番茄，切配 2 秒后取走。",
            "按 E 加入同一盘，再端盘。"});
        recipe(456, "香煎鸡排", "140 分", {
            "取鸡肉，切配 2 秒后按 E 取走。",
            "到加热台按 E 放入鸡肉。",
            "加热 5 秒，熟后按 E 取走。",
            "到装盘台按 E 装盘，再端盘。"});
        recipe(848, "鸡肉能量碗", "180 分", {
            "取生菜，切配 2 秒后取走。",
            "按 E 装盘，盘子留在装盘台。",
            "取鸡肉，切配 2 秒再加热 5 秒。",
            "取熟鸡肉，加入同一盘再端盘。"});
        label(screen_, "再出餐", 23, {64, 202}, gold);
        label(screen_, "装齐后，空手面对装盘台再按 E 端盘。到出餐口按 E 交付，订单超时前交对菜才得分。", 20, {177, 202});
        label(screen_, "鸡肉熟后再过 4 秒会烧焦。取走焦物，投入垃圾桶。", 18, {320, 127}, muted);
        label(screen_, "提前端盘可放回装盘台补料。营业结束时达到目标分即可过关。", 18, {320, 93}, muted);
        button(screen_, "返回主菜单", {163, 110}, 198, [this] { navigate([this] { showMenu(); }); });
    }

    void showLevels() {
        leave();
        page();
        auto* cards = DrawNode::create();
        screen_->addChild(cards);
        label(screen_, "选择厨房", 52, {64, 599});
        label(screen_, "浅色标出工位，圆点标出起点。", 19, {67, 541}, muted);
        for (std::size_t i = 0; i < levels_.size(); ++i) {
            const float x = 64 + 584 * static_cast<float>(i);
            const auto& level = levels_[i];
            panelAt(cards, {x, 230, 568, 254});
            art::thumbnail(cards, level, {x + 16, 246, 278, 222}, i != 0);
            label(screen_, level.name, 33, {x + 314, 430});
            label(screen_, i == 0 ? "取料集中，适合熟悉动线" : "工位分散，适合并行备菜",
                  17, {x + 314, 387}, muted);
            art::rule(cards, {x + 314, 362}, {x + 546, 362}, 1, border);
            label(screen_, clockText(level.durationMs) + "   ·   目标 " + std::to_string(level.targetScore) + " 分",
                  20, {x + 314, 336}, gold);
            button(screen_, "进入厨房", {x + 430, 280}, 232,
                   [this, i] { navigate([this, i] { begin(i); }); }, ButtonStyle::Accent);
        }
        selectionError_ = label(screen_, "", 18, {281, 154}, coral);
        button(screen_, "返回主菜单", {163, 154}, 198, [this] { navigate([this] { showMenu(); }); });
        if (!preview_) {
            label(screen_, "连续出餐可得额外分数", 17, {971, 154}, muted, 1);
            button(screen_, comboEnabled_ ? "连击奖励 开" : "连击奖励 关", {1100, 154}, 232, [this] {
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
        tutorial_ = !preview_ && !visitedFirst_ && state_.levelId == "level1";
        visitedFirst_ = visitedFirst_ || tutorial_;
        showBoard();
        consume(result);
        render(0);
    }

    void showBoard() {
        clearInput(true);
        page();
        auto* layout = DrawNode::create();
        screen_->addChild(layout);
        panelAt(layout, {34, 79, 833, 460});
        panelAt(layout, {889, 79, 357, 460});
        panelAt(layout, {889, 552, 357, 124});
        art::outline(layout, {45, 90, 811, 438}, rgb(0x415547));
        art::rectangle(layout, {51, 97, 799, 424}, rgb(0x1d2a23));
        art::rule(layout, {914, 633}, {1220, 633}, 1, border);
        art::rule(layout, {1042, 576}, {1042, 622}, 1, border);
        label(screen_, "待做订单", 17, {34, 693}, muted);
        label(screen_, state_.levelName, 21, {913, 651}, gold);
        label(screen_, "剩余时间", 15, {913, 615}, muted);
        label(screen_, "得分 / 目标", 15, {1061, 615}, muted);
        timer_ = label(screen_, "", 32, {912, 583});
        score_ = label(screen_, "", 28, {1060, 583});
        metricBars_ = DrawNode::create();
        screen_->addChild(metricBars_);
        noOrders_ = label(screen_, "暂时没有待做订单", 17, {52, 604}, muted);
        for (std::size_t i = 0; i < orders_.size(); ++i) {
            auto& card = orders_[i];
            auto* root = DrawNode::create();
            root->setPosition({34 + 278 * static_cast<float>(i), 552});
            screen_->addChild(root);
            art::receipt(root, {0, 0, 264, 118}, true);
            art::rule(root, {13, 70}, {251, 70}, 1, rgb(0xcdbb95));
            card.root = root;
            card.details = DrawNode::create();
            root->addChild(card.details);
            card.name = label(root, "", 23, {13, 92}, paperInk);
            card.time = label(root, "", 19, {250, 92}, paperInk, 1);
            card.requirements = label(root, "", 16, {43, 41}, paperMuted);
        }
        tile_ = std::min(63.f, std::min(620.f / static_cast<float>(state_.grid.front().size()),
                                      440.f / static_cast<float>(state_.grid.size())));
        const bool late = state_.levelId == "level2";
        art::room(layout, state_.grid, boardCenter, tile_, late);
        for (const auto& station : state_.stations) art::fixture(layout, point(station.pos), tile_, station.kind);
        board_ = DrawNode::create();
        screen_->addChild(board_);
        stationLabels_.clear();
        for (const auto& station : state_.stations) {
            const auto at = point(station.pos);
            label(screen_, stationName(station.kind), 14, at + Vec2(0, 21), text, .5f);
            stationLabels_.push_back(label(screen_, "", 12, at + Vec2(0, -19), muted, .5f));
        }
        playerAt_ = point(state_.player.pos);
        blockedSeconds_ = 0;
        art::rectangle(layout, {913, 445, 62, 62}, rgb(0x1e2d26));
        art::outline(layout, {913, 445, 62, 62}, border);
        heldIcon_ = DrawNode::create();
        screen_->addChild(heldIcon_);
        label(screen_, "手持", 16, {993, 495}, muted);
        held_ = label(screen_, "", 22, {993, 465});
        art::rule(layout, {913, 429}, {1222, 429}, 1, border);
        art::rule(layout, {913, 327}, {1222, 327}, 1, border);
        label(screen_, "面向工位", 16, {913, 405}, muted);
        facing_ = label(screen_, "", 23, {913, 374});
        stationState_ = label(screen_, "", 15, {913, 348}, muted);
        actionKey_ = keycap(screen_, "E", {1204, 371}, 32);
        guide_ = label(screen_, "", 17, {525, 40}, gold);
        label(screen_, "厨房提示", 16, {913, 306}, muted);
        art::rectangle(layout, {913, 224, 309, 62}, rgb(0x1d2c25));
        art::rectangle(layout, {913, 224, 3, 62}, rgb(0x799379));
        feedbackLabel_ = label(screen_, "", 19, {928, 255}, gold);
        feedbackLabel_->setMaxLineWidth(280);
        combo_ = label(screen_, "", 17, {913, 191}, mint);
        button(screen_, "暂停  Esc", {1067, 119}, 308, [this] { navigate([this] { togglePause(); }); });
        keycap(screen_, "WASD", {69, 40}, 70);
        label(screen_, "或方向键移动", 15, {115, 40}, muted);
        keycap(screen_, "E", {285, 40}, 31);
        label(screen_, "交互", 15, {310, 40}, muted);
        keycap(screen_, "Esc", {411, 40}, 47);
        label(screen_, "暂停", 15, {444, 40}, muted);
    }

    Vec2 point(GridPos pos) const {
        return art::tileCenter(pos, state_.grid, boardCenter, tile_);
    }

    void render(float dt) {
        change(timer_, clockText(state_.remainingMs));
        change(score_, std::to_string(state_.stats.score) + " / " + std::to_string(state_.stats.targetScore));
        change(held_, itemText(state_.player.held));
        const auto& plate = activePlate(state_);
        auto hint = nextStep(state_);
        if (tutorial_ && state_.stats.servedCount == 0) {
            auto step = hint;
            if (state_.player.held.kind == ItemKind::None && hint == "按订单取料，切配后装盘") {
                step = "做沙拉先去生菜箱按 E 取生菜，切好后放进盘中";
            }
            std::replace(step.begin(), step.end(), '\n', ' ');
            change(guide_, "首单指引  ·  " + step);
        } else {
            change(guide_, "");
        }
        change(feedbackLabel_, feedback_.empty() ? hint : feedback_.front().message);
        feedbackLabel_->setTextColor(Color4B(feedback_.empty() ? muted : feedback_.front().tone));
        timer_->setTextColor(Color4B(state_.remainingMs <= 20000 ? coral : text));
        noOrders_->setVisible(state_.orders.empty() && state_.phase != GamePhase::Finished);
        heldIcon_->clear();
        if (state_.player.held.kind == ItemKind::None) {
            art::rule(heldIcon_, {933, 476}, {955, 476}, 1.3f, border);
        } else {
            art::object(heldIcon_, {944, 477}, state_.player.held, 1.5f);
        }
        const auto& stats = state_.stats;
        score_->setTextColor(Color4B(stats.targetReached ? mint : text));
        metricBars_->clear();
        const auto gaugeTrack = rgb(0x3b5144);
        art::rectangle(metricBars_, {913, 561, 111, 4}, gaugeTrack);
        art::rectangle(metricBars_, {1061, 561, 160, 4}, gaugeTrack);
        const float timeFraction = std::clamp(static_cast<float>(state_.remainingMs) /
            std::max(1.f, static_cast<float>(state_.remainingMs + state_.elapsedMs)), 0.f, 1.f);
        if (timeFraction > 0) {
            art::rectangle(metricBars_, {913, 561, 111 * timeFraction, 4}, state_.remainingMs <= 20000 ? coral : gold);
        }
        const float scoreFraction = std::clamp(static_cast<float>(stats.score) /
                                               std::max(1.f, static_cast<float>(stats.targetScore)), 0.f, 1.f);
        if (scoreFraction > 0) art::rectangle(metricBars_, {1061, 561, 160 * scoreFraction, 4}, mint);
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
            card.time->setTextColor(Color4B(urgent ? paperRed : paperInk));
            change(card.name, recipe ? recipe->name : "订单");
            change(card.time, (urgent ? "急 " : "") + clockText(order.remainingMs));
            std::string requirements;
            card.details->clear();
            const float progress = std::clamp(static_cast<float>(order.remainingMs) /
                std::max(1.f, static_cast<float>(order.deadlineMs - order.spawnMs)), 0.f, 1.f);
            art::rectangle(card.details, {13, 12, 238, 3}, rgb(0xdbcbab));
            if (progress > 0) {
                art::rectangle(card.details, {13, 12, 238 * progress, 3}, urgent ? paperRed : rgb(0x6b825f));
            }
            if (recipe) {
                float row = recipe->requirements.size() > 1 ? 52.f : 42.f;
                for (const auto& entry : recipe->requirements) {
                    if (!requirements.empty()) requirements += "\n";
                    requirements += std::string(ingredientName(entry.kind)) + " · " + preparation(entry.state);
                    art::ingredient(card.details, {24, row}, entry, .72f);
                    if (fitsOrder(plate, *recipe) && containsFood(plate.plateContents, entry)) {
                        const auto green = rgb(0x277344);
                        art::rule(card.details, {226, row}, {231, row - 5}, 3, green);
                        art::rule(card.details, {231, row - 5}, {241, row + 6}, 3, green);
                    }
                    row -= 20;
                }
            }
            change(card.requirements, requirements);
        }

        board_->clear();
        if (blockedSeconds_ > 0) {
            const auto impact = point(state_.player.pos) + art::facingVector(state_.player.facing) * (tile_ / 2);
            art::rule(board_, impact + Vec2(-4, -4), impact + Vec2(4, 4), 2, coral);
            art::rule(board_, impact + Vec2(-4, 4), impact + Vec2(4, -4), 2, coral);
        }
        const char* selected = "没有相邻工位";
        std::string selectedState = "走到工位前并转向";
        for (std::size_t i = 0; i < state_.stations.size(); ++i) {
            const auto& station = state_.stations[i];
            const auto at = point(station.pos);
            const bool focused = state_.player.facingStationId == station.id;
            const bool burnt = station.process == ProcessState::Burnt;
            const bool occupied = station.item.kind != ItemKind::None;
            if (focused) {
                selected = stationName(station.kind);
                selectedState = processText(station);
                if (station.kind == StationKind::Plating) {
                    if (!occupied) {
                        selectedState = "先从取盘处拿空盘，按 E 放下";
                    } else if (state_.player.held.kind == ItemKind::None) {
                        selectedState = itemText(station.item) + "  ·  E 端盘";
                    } else {
                        selectedState = itemText(station.item) + "  ·  E 加料";
                    }
                }
                art::target(board_, at, tile_);
            }
            if (station.item.kind == ItemKind::None) {
                const auto icon = at + Vec2(0, 4);
                switch (station.kind) {
                case StationKind::LettuceSupply: art::ingredient(board_, icon, {IngredientKind::Lettuce, IngredientState::Raw}); break;
                case StationKind::TomatoSupply: art::ingredient(board_, icon, {IngredientKind::Tomato, IngredientState::Raw}); break;
                case StationKind::ChickenSupply: art::ingredient(board_, icon, {IngredientKind::Chicken, IngredientState::Raw}); break;
                default: break;
                }
            } else {
                art::object(board_, at + Vec2(0, 4), station.item, .92f);
            }
            if (station.kind == StationKind::Plating && occupied) {
                std::string contents;
                for (const auto& food : station.item.plateContents) {
                    if (!contents.empty()) contents += "+";
                    contents += ingredientName(food.kind);
                }
                change(stationLabels_[i], contents.empty() ? "空盘" : contents);
            } else {
                change(stationLabels_[i], station.burnRemainingMs > 0 ?
                   "趁热 " + clockText(station.burnRemainingMs) : (occupied || focused ? processText(station) : ""));
            }
            const auto stateColor = burnt ? coral : (station.burnRemainingMs > 0 ? gold : muted);
            stationLabels_[i]->setTextColor(Color4B(stateColor));
            if (station.processTotalMs > 0) {
                const float fraction = station.burnRemainingMs > 0 ?
                    static_cast<float>(station.burnRemainingMs) / static_cast<float>(kBurnAfterCookMs) :
                    static_cast<float>(station.processElapsedMs) / static_cast<float>(station.processTotalMs);
                art::rectangle(board_, {at.x - 22, at.y - 12, 44, 3}, rgb(0x1b2822));
                if (fraction > 0) {
                    art::rectangle(board_, {at.x - 22, at.y - 12, 44 * std::min(1.f, fraction), 3},
                                   burnt ? coral : (station.burnRemainingMs > 0 ? gold : mint));
                }
            }
        }
        change(facing_, selected);
        change(stationState_, selectedState);
        actionKey_->setVisible(state_.player.facingStationId != kNoStation);
        const auto target = point(state_.player.pos);
        playerAt_ += (target - playerAt_) * (dt > 0 ? std::min(1.f, dt * 18.f) : 1.f);
        art::chef(board_, playerAt_, state_.player.facing, state_.player.held);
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
        if (result.code == ResultCode::IncompleteDish && !state_.player.held.plateContents.empty()) {
            notify(plateHint(state_), coral);
        } else if (failed) {
            notify(resultText(result.code), coral);
        }
        for (const auto& event : result.events) {
            if (event.type == EventType::LevelStarted || event.type == EventType::LevelRestarted) feedback_.clear();
            // Keep the next action visible instead of queuing routine pickup messages.
            if (event.type == EventType::ItemTaken || event.type == EventType::ItemPlaced ||
                event.type == EventType::IngredientAdded || event.type == EventType::ProcessingStarted) {
                feedback_.clear();
                continue;
            }
            const bool warning = event.type == EventType::FoodBurnt || event.type == EventType::OrderExpired;
            const auto tone = warning ? coral : (event.type == EventType::OrderServed ? mint : text);
            notify(eventText(event, state_), tone);
        }
    }

    void notify(const std::string& message, const Color4F& tone) {
        if (message.empty() || (!feedback_.empty() && feedback_.back().message == message)) return;
        if (feedback_.size() == 3) feedback_.pop_front();
        if (feedback_.empty()) messageSeconds_ = 2.1f;
        feedback_.push_back({message, tone});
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
        art::rectangle(overlay_, {0, 0, 1280, 720}, rgb(0x101915, .76f));
        art::receipt(overlay_, {381, 132, 518, 456}, false);
        const auto accent = finished && !state_.stats.targetReached ? paperRed : rgb(0x41634e);
        art::rectangle(overlay_, {381, 583, 518, 5}, accent);
        art::rule(overlay_, {414, 460}, {866, 460}, 1, rgb(0xc7b692));
        screen_->addChild(overlay_, 5);
        // Block the underlying pause button while the overlay is visible.
        auto* barrier = EventListenerTouchOneByOne::create();
        barrier->setSwallowTouches(true);
        barrier->onTouchBegan = [](Touch*, Event*) { return true; };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(barrier, overlay_);
        label(overlay_, state_.levelName, 18, {640, 550}, paperMuted, .5f);
        label(overlay_, finished ? (state_.stats.targetReached ? "营业达标" : "营业未达标") : "营业已暂停",
              44, {640, 501}, accent, .5f);
        if (finished) {
            label(overlay_, "得分 " + std::to_string(state_.stats.score) + "  /  目标 " +
                  std::to_string(state_.stats.targetScore), 32, {640, 413}, paperInk, .5f);
            label(overlay_, "已出餐 " + std::to_string(state_.stats.servedCount) + "　　超时 " +
                  std::to_string(state_.stats.expiredCount), 20, {640, 364}, paperMuted, .5f);
            button(overlay_, "重新开始", {640, 282}, 322, [this] { navigate([this] { restart(); }); },
                   ButtonStyle::Accent);
            button(overlay_, "选择关卡", {555, 216}, 152, [this] { navigate([this] { showLevels(); }); },
                   ButtonStyle::Paper);
        } else {
            label(overlay_, "先放空盘，食材逐份加工后按 E 装进同一盘", 18, {640, 428}, paperMuted, .5f);
            label(overlay_, "装齐后再按 E 端盘，到出餐口按 E", 19, {640, 394}, accent, .5f);
            button(overlay_, "继续营业", {640, 335}, 322, [this] { navigate([this] { togglePause(); }); },
                   ButtonStyle::Accent);
            button(overlay_, "重新开始", {555, 269}, 152, [this] { navigate([this] { restart(); }); },
                   ButtonStyle::Paper);
        }
        button(overlay_, "返回主菜单", {725, finished ? 216.f : 269.f}, 152,
               [this] { navigate([this] { showMenu(); }); }, ButtonStyle::Paper);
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
    std::deque<Feedback> feedback_;
    std::function<void()> navigation_;
    Vec2 playerAt_;
    Node* screen_ = nullptr;
    DrawNode* overlay_ = nullptr;
    DrawNode* board_ = nullptr;
    DrawNode* heldIcon_ = nullptr;
    DrawNode* metricBars_ = nullptr;
    DrawNode* actionKey_ = nullptr;
    Label* selectionError_ = nullptr;
    Label* timer_ = nullptr;
    Label* score_ = nullptr;
    Label* noOrders_ = nullptr;
    Label* held_ = nullptr;
    Label* facing_ = nullptr;
    Label* stationState_ = nullptr;
    bool visitedFirst_ = false;
    bool tutorial_ = false;
    Label* guide_ = nullptr;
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
