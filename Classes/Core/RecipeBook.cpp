#include "Core/RecipeBook.h"

#include <algorithm>

namespace kitchen::core {
namespace {

bool sameIngredient(Ingredient a, Ingredient b) {
    return a.kind == b.kind && a.state == b.state;
}

auto countIngredient(const std::vector<Ingredient>& items, Ingredient ingredient) {
    return std::count_if(items.begin(), items.end(), [&](Ingredient item) {
        return sameIngredient(item, ingredient);
    });
}

bool isSubset(const std::vector<Ingredient>& subset, const std::vector<Ingredient>& requirements) {
    return subset.size() <= requirements.size() &&
           std::all_of(subset.begin(), subset.end(), [&](Ingredient ingredient) {
               return countIngredient(subset, ingredient) <= countIngredient(requirements, ingredient);
           });
}

} // namespace

const std::vector<RecipeInfo>& recipes() {
    using Kind = IngredientKind;
    using State = IngredientState;
    static const std::vector<RecipeInfo> entries{
        {RecipeId::R1, "田园沙拉", {{Kind::Lettuce, State::Chopped}, {Kind::Tomato, State::Chopped}}, 100},
        {RecipeId::R2, "香煎鸡排", {{Kind::Chicken, State::Cooked}}, 140},
        {RecipeId::R3, "鸡肉能量碗", {{Kind::Chicken, State::Cooked}, {Kind::Lettuce, State::Chopped}}, 180},
    };
    return entries;
}

bool isRecipe(RecipeId id) {
    return std::any_of(recipes().begin(), recipes().end(),
                       [id](const RecipeInfo& recipe) { return recipe.id == id; });
}

bool isFinishedIngredient(Ingredient ingredient) {
    switch (ingredient.kind) {
    case IngredientKind::Lettuce:
    case IngredientKind::Tomato:
        return ingredient.state == IngredientState::Chopped;
    case IngredientKind::Chicken:
        return ingredient.state == IngredientState::Cooked;
    }
    return false;
}

bool containsBurnt(const std::vector<Ingredient>& ingredients) {
    return std::any_of(ingredients.begin(), ingredients.end(),
                       [](Ingredient ingredient) { return ingredient.state == IngredientState::Burnt; });
}

bool fitsRecipe(const std::vector<Ingredient>& plate, Ingredient added) {
    auto candidate = plate;
    candidate.push_back(added);
    return std::any_of(recipes().begin(), recipes().end(), [&](const RecipeInfo& recipe) {
        return isSubset(candidate, recipe.requirements);
    });
}

const RecipeInfo* matchRecipe(const std::vector<Ingredient>& plate) {
    const auto match = std::find_if(recipes().begin(), recipes().end(), [&](const RecipeInfo& recipe) {
        return std::is_permutation(plate.begin(), plate.end(),
                                   recipe.requirements.begin(), recipe.requirements.end(),
                                   sameIngredient);
    });
    return match == recipes().end() ? nullptr : &*match;
}

} // namespace kitchen::core
