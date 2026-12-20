
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

cocos2d::CCScene* createMultiplayerScene();

class $modify(MultiplayerMenuLayer, MenuLayer) {

    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();

        // Load custom Multiplayer button
        auto sprite = CCSprite::create(
            "mainmenubutton.png"_spr
        );

        if (!sprite) {
            log::error("Failed to load Multiplayer button image!");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(MultiplayerMenuLayer::onMultiplayer)
        );

        button->setScale(0.65f);

        // Position near the right-side menu buttons
        button->setPosition({
            winSize.width - 85.f,
            winSize.height * 0.5f
        });

        // Add to the original Geometry Dash menu
        auto menu = this->getChildByID("main-menu");

        if (menu) {
            menu->addChild(button);
        } else {
            log::error("Could not find the original main-menu!");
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
