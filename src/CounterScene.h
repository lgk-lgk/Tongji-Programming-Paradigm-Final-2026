#ifndef COCOS_ENVIRONMENT_TEST_SRC_COUNTER_SCENE_H_
#define COCOS_ENVIRONMENT_TEST_SRC_COUNTER_SCENE_H_

#include "Counter.h"
#include "cocos2d.h"

class CounterScene final : public cocos2d::Scene {
 public:
  CREATE_FUNC(CounterScene);
  bool init() override;

 private:
  void RefreshCount();

  Counter counter_;
  cocos2d::Label* count_label_ = nullptr;
};

#endif  // COCOS_ENVIRONMENT_TEST_SRC_COUNTER_SCENE_H_