#include "../KitchenScene.h"
#include "MockGameSession.h"

#include "cocos2d.h"

namespace {

class PreviewApp final : private cocos2d::Application {
public:
    bool applicationDidFinishLaunching() override {
        auto* director = cocos2d::Director::getInstance();
        auto* view = cocos2d::GLViewImpl::createWithRect("Kitchen Rush - Mock Preview",
            cocos2d::Rect(0, 0, 1120, 630), 1, true);
        if (!view) return false;
        director->setOpenGLView(view);
        director->setDisplayStats(false);
        director->setAnimationInterval(1.0 / 60.0);
        view->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);
        auto* scene = kitchen::makeKitchenScene([] {
            return std::make_unique<kitchen::MockGameSession>();
        }, true);
        if (!scene) return false;
        director->runWithScene(scene);
        return true;
    }

    void applicationDidEnterBackground() override {
        cocos2d::Director::getInstance()->stopAnimation();
    }

    void applicationWillEnterForeground() override {
        cocos2d::Director::getInstance()->startAnimation();
    }
};

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    PreviewApp app;
    return cocos2d::Application::getInstance()->run();
}
