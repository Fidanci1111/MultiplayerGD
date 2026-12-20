
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Function from MultiplayerLayer.cpp
cocos2d::CCScene* createMultiplayerScene();

class $modify(MultiplayerMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();

        // Load the exact filename registered in mod.json
        auto sprite = CCSprite::create(
            "MainMenuButton.png"_spr
        );

        if (!sprite) {
            log::error("Could not load MainMenuButton.png!");
            return true;
        }

        // Create Multiplayer button
        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(MultiplayerMenuLayer::onMultiplayer)
        );

        button->setScale(0.65f);

        // Temporary position on the right side
        button->setPosition({
            winSize.width - 85.f,
            winSize.height / 2.f
        });

        // Use the original Geometry Dash menu
        auto menu = this->getChildByID("main-menu");

        if (menu) {
            menu->addChild(button);
        } else {
            log::error("Could not find main-menu!");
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
