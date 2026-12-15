#include "LevelCatalog.h"

namespace kitchen {
namespace {

ScheduledOrder order(Millis spawn, RecipeId recipe, Millis lifetime) {
    ScheduledOrder value;
    value.spawnMs = spawn;
    value.recipe = recipe;
    value.lifetimeMs = lifetime;
    return value;
}

}

std::vector<LevelConfig> makeLevels() {
    LevelConfig corner;
    corner.id = "level1";
    corner.name = "街角小馆";
    corner.grid = {
        "#########", "#LTC.D.S#", "#.......#", "#K.....A#",
        "#.......#", "#H.W.X..#", "#########",
    };
    corner.spawn.x = 4;
    corner.spawn.y = 4;
    corner.spawnFacing = Direction::Up;
    corner.durationMs = 180000;
    corner.targetScore = 240;
    corner.schedule = {
        order(0, RecipeId::R1, 85000), order(0, RecipeId::R2, 85000),
        order(45000, RecipeId::R1, 75000), order(90000, RecipeId::R2, 75000),
        order(120000, RecipeId::R3, 65000),
    };

    LevelConfig diner;
    diner.id = "level2";
    diner.name = "深夜食堂";
    diner.grid = {
        "#########", "#D.S...X#", "#.......#", "#L.K.H.A#",
        "#.......#", "#T.C.W..#", "#########",
    };
    diner.spawn.x = 4;
    diner.spawn.y = 2;
    diner.spawnFacing = Direction::Down;
    diner.durationMs = 210000;
    diner.targetScore = 420;
    diner.schedule = {
        order(0, RecipeId::R3, 85000), order(0, RecipeId::R1, 75000),
        order(30000, RecipeId::R2, 75000), order(60000, RecipeId::R3, 80000),
        order(90000, RecipeId::R1, 70000), order(120000, RecipeId::R2, 75000),
        order(150000, RecipeId::R3, 65000),
    };
    return {corner, diner};
}

}
