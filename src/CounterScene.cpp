#include "CounterScene.h"

#include <string>

namespace {

cocos2d::Node* MakeButtonFace(const std::string& title,
                              const cocos2d::Color4B& color) {
  constexpr float kWidth = 144;
  constexpr float kHeight = 50;
  auto* face = cocos2d::LayerColor::create(color, kWidth, kHeight);
  auto* text = cocos2d::Label::createWithSystemFont(title, "Arial", 22);
  text->setPosition(kWidth / 2, kHeight / 2);
  face->addChild(text);
  return face;
}

cocos2d::MenuItemSprite* MakeButton(const std::string& title,
                                    const cocos2d::ccMenuCallback& on_click) {
  auto* normal = MakeButtonFace(title, cocos2d::Color4B(42, 67, 95, 255));
  auto* pressed = MakeButtonFace(title, cocos2d::Color4B(59, 103, 156, 255));
  return cocos2d::MenuItemSprite::create(normal, pressed, on_click);
}

}  // namespace

bool CounterScene::init() {
  if (!cocos2d::Scene::init()) {
    return false;
  }
  const std::string heading =
      cocos2d::FileUtils::getInstance()->getStringFromFile("heading.txt");
  if (heading.empty()) {
    return false;
  }

  auto* director = cocos2d::Director::getInstance();
  const auto size = director->getVisibleSize();
  const auto origin = director->getVisibleOrigin();
  const float center_x = origin.x + size.width / 2;
  const float center_y = origin.y + size.height / 2;

  addChild(cocos2d::LayerColor::create(cocos2d::Color4B(22, 30, 42, 255)));
  auto* heading_label = cocos2d::Label::createWithSystemFont(heading, "Arial", 31);
  heading_label->setPosition(center_x, center_y + 92);
  addChild(heading_label);

  count_label_ = cocos2d::Label::createWithSystemFont("", "Arial", 28);
  count_label_->setPosition(center_x, center_y + 20);
  addChild(count_label_);
  RefreshCount();

  auto* add_button = MakeButton("Add 1", [this](cocos2d::Ref*) {
    counter_.Increment();
    RefreshCount();
  });
  auto* close_button = MakeButton("Close", [director](cocos2d::Ref*) {
    director->end();
  });
  auto* menu = cocos2d::Menu::create(add_button, close_button, nullptr);
  menu->alignItemsHorizontallyWithPadding(20);
  menu->setPosition(center_x, center_y - 62);
  addChild(menu);
  return true;
}

void CounterScene::RefreshCount() {
  count_label_->setString("Count: " + std::to_string(counter_.value()));
}