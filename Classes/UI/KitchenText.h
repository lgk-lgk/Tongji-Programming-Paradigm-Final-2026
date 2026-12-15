#pragma once

#include "GameContract.h"

namespace kitchen {

std::string clockText(Millis milliseconds);
const char* stationName(StationKind kind);
const char* ingredientName(IngredientKind kind);
const char* preparation(IngredientState state);
std::string itemText(const Item& value);
const char* resultText(ResultCode code);
std::string eventText(const GameEvent& event, const GameSnapshot& snapshot);
const RecipeInfo* recipeInfo(const GameSnapshot& snapshot, RecipeId id);

}
