
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Function implemented in MultiplayerLayer.cpp
cocos2d::CCScene* createMultiplayerScene();

class $modify(MultiplayerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();

        auto sprite = CCSprite::createWithSpriteFrameName(
            "GJ_playBtn2_001.png"
        );

        if (!sprite) {
            return true;
        }

    auto sprite = CCSprite::create(
    "mainmenubutton.png"_spr
);

if (!sprite) {
    return true;
}

auto button = CCMenuItemSpriteExtra::create(
    sprite,
    this,
    menu_selector(MultiplayerMenuLayer::onMultiplayer)
);

        button->setScale(0.65f);
        button->setPosition({
            winSize.width - 35.f,
            winSize.height / 2.f
        });

        if (auto menu = this->getChildByID("main-menu")) {
            menu->addChild(button);
        }

        return true;
    }

    void onMultiplayer(CCObject*) {
        auto scene = createMultiplayerScene();

        if (scene) {
            CCDirector::get()->pushScene(scene);
        }
    }
};
