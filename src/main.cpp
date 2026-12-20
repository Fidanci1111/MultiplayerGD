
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

        // Load your custom button image
        auto sprite = CCSprite::create(
            "mainmenubutton.png"_spr
        );

        if (!sprite) {
            log::error("Could not load mainmenubutton.png");
            return true;
        }

        // Create the multiplayer button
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

        // Create a separate menu
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        menu->addChild(button);

        return true;
    }

    void onMultiplayer(CCObject*) {
        auto scene = createMultiplayerScene();

        if (scene) {
            CCDirector::get()->pushScene(scene);
        }
    }
};
