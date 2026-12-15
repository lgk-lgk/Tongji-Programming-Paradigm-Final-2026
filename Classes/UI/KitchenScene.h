#pragma once

#include "GameContract.h"

#include <functional>

namespace cocos2d { class Scene; }

namespace kitchen {

using SessionFactory = std::function<std::unique_ptr<IGameSession>()>;
cocos2d::Scene* makeKitchenScene(SessionFactory factory, bool preview = false);

}
