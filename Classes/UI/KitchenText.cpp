#include "KitchenText.h"

#include <algorithm>

namespace kitchen {

std::string clockText(Millis ms) {
    const auto seconds = ms / 1000 + (ms % 1000 > 0);
    return std::to_string(seconds / 60) + (seconds % 60 < 10 ? ":0" : ":") +
           std::to_string(seconds % 60);
}

const char* stationName(StationKind kind) {
    switch (kind) {
    case StationKind::LettuceSupply: return "生菜箱";
    case StationKind::TomatoSupply: return "番茄箱";
    case StationKind::ChickenSupply: return "鸡肉箱";
    case StationKind::Cutting: return "切配台";
    case StationKind::Heating: return "加热台";
    case StationKind::PlateSupply: return "取盘处";
    case StationKind::Plating: return "装盘台";
    case StationKind::Counter: return "暂存台";
    case StationKind::Serving: return "出餐口";
    case StationKind::Trash: return "垃圾桶";
    }
    return "";
}

const char* ingredientName(IngredientKind kind) {
    switch (kind) {
    case IngredientKind::Lettuce: return "生菜";
    case IngredientKind::Tomato: return "番茄";
    case IngredientKind::Chicken: return "鸡肉";
    }
    return "";
}

const char* preparation(IngredientState state) {
    switch (state) {
    case IngredientState::Raw: return "未加工";
    case IngredientState::Chopped: return "切配";
    case IngredientState::Cooked: return "切配后加热";
    case IngredientState::Burnt: return "烧焦";
    }
    return "";
}

std::string itemText(const Item& value) {
    if (value.kind == ItemKind::None) return "空手";
    if (value.kind == ItemKind::Ingredient) {
        return std::string(ingredientName(value.ingredient.kind)) + " · " + preparation(value.ingredient.state);
    }
    if (value.plateContents.empty()) return "空餐盘";
    std::string text = "餐盘 · ";
    for (std::size_t i = 0; i < value.plateContents.size(); ++i) {
        if (i != 0) text += " + ";
        text += ingredientName(value.plateContents[i].kind);
    }
    return text;
}

const char* resultText(ResultCode code) {
    switch (code) {
    case ResultCode::Ok: return "";
    case ResultCode::Blocked: return "前方不可通行";
    case ResultCode::InvalidDirection: return "无效方向";
    case ResultCode::NoStation: return "请面对相邻工位";
    case ResultCode::HandOccupied: return "手上已有物品";
    case ResultCode::EmptyHand: return "请先拿取物品";
    case ResultCode::StationOccupied: return "工位已被占用";
    case ResultCode::StationEmpty: return "工位上没有物品";
    case ResultCode::Processing: return "加工尚未完成";
    case ResultCode::InvalidItem: return "此工位不接受该物品";
    case ResultCode::InvalidIngredientState: return "食材加工状态不符";
    case ResultCode::PlateRequired: return "需要餐盘";
    case ResultCode::InvalidCombination: return "该食材组合不符合菜谱";
    case ResultCode::IncompleteDish: return "菜品不完整或配方不符";
    case ResultCode::BurntDish: return "烧焦菜品不能出餐";
    case ResultCode::NoActiveOrder: return "没有匹配的有效订单";
    case ResultCode::InvalidLevel: return "关卡配置无效";
    case ResultCode::InvalidDelta: return "时间参数无效";
    case ResultCode::NoLevel: return "请先选择关卡";
    case ResultCode::NotRunning: return "当前不能进行游戏操作";
    case ResultCode::NotPaused: return "当前未暂停";
    }
    return "";
}

const RecipeInfo* recipeInfo(const GameSnapshot& snapshot, RecipeId id) {
    const auto match = std::find_if(snapshot.recipes.begin(), snapshot.recipes.end(),
                                    [id](const RecipeInfo& recipe) { return recipe.id == id; });
    return match == snapshot.recipes.end() ? nullptr : &*match;
}

std::string eventText(const GameEvent& event, const GameSnapshot& snapshot) {
    const auto* recipe = recipeInfo(snapshot, event.recipe);
    const std::string name = recipe ? recipe->name : "订单";
    switch (event.type) {
    case EventType::ItemTaken: return "已拿取物品";
    case EventType::ItemPlaced: return "已放置物品";
    case EventType::IngredientAdded: return "已加入餐盘";
    case EventType::ItemDiscarded: return "已清理物品";
    case EventType::ProcessingStarted: return "开始加工";
    case EventType::ProcessingCompleted: return "加工完成，可以取走";
    case EventType::FoodBurnt: return "食材烧焦，请清理";
    case EventType::OrderServed: return name + "已出餐  +" + std::to_string(event.scoreDelta);
    case EventType::OrderExpired: return name + "订单超时";
    case EventType::OrderSkipped: return "订单已满，跳过" + name;
    case EventType::ComboChanged: return event.comboCount == 0 ? "连击已清零" : "";
    default: return {};
    }
}

}
