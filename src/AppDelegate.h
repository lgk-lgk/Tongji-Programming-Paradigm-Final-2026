#ifndef COCOS_ENVIRONMENT_TEST_SRC_APP_DELEGATE_H_
#define COCOS_ENVIRONMENT_TEST_SRC_APP_DELEGATE_H_

#include "cocos2d.h"

class AppDelegate final : private cocos2d::Application {
 public:
  bool applicationDidFinishLaunching() override;
  void applicationDidEnterBackground() override;
  void applicationWillEnterForeground() override;
};

#endif  // COCOS_ENVIRONMENT_TEST_SRC_APP_DELEGATE_H_