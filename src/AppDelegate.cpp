#include "AppDelegate.h"

#include "CounterScene.h"

bool AppDelegate::applicationDidFinishLaunching() {
  auto* director = cocos2d::Director::getInstance();
  auto* view = cocos2d::GLViewImpl::createWithRect(
      "CocosEnvironmentTest", cocos2d::Rect(0, 0, 720, 420));
  if (view == nullptr) {
    return false;
  }

  director->setOpenGLView(view);
  director->setDisplayStats(false);
  director->setAnimationInterval(1.0 / 60.0);
  view->setDesignResolutionSize(720, 420, ResolutionPolicy::SHOW_ALL);

  auto* files = cocos2d::FileUtils::getInstance();
  files->addSearchPath("Resources", true);
  auto* scene = CounterScene::create();
  if (scene == nullptr) {
    return false;
  }

  director->runWithScene(scene);
  return true;
}

void AppDelegate::applicationDidEnterBackground() {
  cocos2d::Director::getInstance()->stopAnimation();
}

void AppDelegate::applicationWillEnterForeground() {
  cocos2d::Director::getInstance()->startAnimation();
}