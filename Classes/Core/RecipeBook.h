#pragma once

#include "Shared/GameContract.h"

namespace kitchen::core {

const std::vector<RecipeInfo>& recipes();
bool isRecipe(RecipeId id);
bool isFinishedIngredient(Ingredient ingredient);
bool containsBurnt(const std::vector<Ingredient>& ingredients);
bool fitsRecipe(const std::vector<Ingredient>& plate, Ingredient added);
const RecipeInfo* matchRecipe(const std::vector<Ingredient>& plate);

} // namespace kitchen::core
