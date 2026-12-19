
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Implemented in MultiplayerLayer.cpp
cocos2d::CCScene* createMultiplayerScene() {
    return MultiplayerHomeLayer::scene();
}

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
            log::error("Multiplayer button sprite could not be loaded");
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
        } else {
            log::error("Main menu node not found");
        }

        return true;
    }

    void onMultiplayer(cocos2d::CCObject* sender) {
        auto scene = createMultiplayerScene();

        if (scene) {
            CCDirector::get()->pushScene(scene);
        } else {
            log::error("Could not create multiplayer scene");
        }
    }
};
