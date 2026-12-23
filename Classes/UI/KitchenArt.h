#pragma once

#include "GameContract.h"
#include "cocos2d.h"

namespace kitchen::art {

cocos2d::Color4F rgb(unsigned value, float opacity = 1.f);

void rectangle(cocos2d::DrawNode* draw, const cocos2d::Rect& area, const cocos2d::Color4F& color);
void rule(cocos2d::DrawNode* draw, cocos2d::Vec2 from, cocos2d::Vec2 to, float width,
          const cocos2d::Color4F& color);
void outline(cocos2d::DrawNode* draw, const cocos2d::Rect& area, const cocos2d::Color4F& color);
void backdrop(cocos2d::Node* parent);
void receipt(cocos2d::DrawNode* draw, const cocos2d::Rect& area, bool darkBackdrop);
void storefront(cocos2d::DrawNode* draw);
void thumbnail(cocos2d::DrawNode* draw, const LevelConfig& level,
               const cocos2d::Rect& area, bool late);

cocos2d::Vec2 tileCenter(GridPos position, const std::vector<std::string>& grid,
                        cocos2d::Vec2 center, float tile);
void room(cocos2d::DrawNode* draw, const std::vector<std::string>& grid,
          cocos2d::Vec2 center, float tile, bool late);
void fixture(cocos2d::DrawNode* draw, cocos2d::Vec2 at, float tile, StationKind kind);
void target(cocos2d::DrawNode* draw, cocos2d::Vec2 at, float tile);
void ingredient(cocos2d::DrawNode* draw, cocos2d::Vec2 at, const Ingredient& value, float scale = 1.f);
void object(cocos2d::DrawNode* draw, cocos2d::Vec2 at, const Item& item, float scale = 1.f);
void chef(cocos2d::DrawNode* draw, cocos2d::Vec2 at, Direction facing, const Item& held);
cocos2d::Vec2 facingVector(Direction direction);

} // namespace kitchen::art
