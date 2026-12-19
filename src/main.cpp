#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "MultiplayerLayer.hpp"

using namespace geode::prelude;

class $modify(MultiplayerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto size = CCDirector::get()->getWinSize();

        auto sprite =
            CCSprite::createWithSpriteFrameName(
                "GJ_playBtn2_001.png"
            );

        if (!sprite) {
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(
                MultiplayerMenuLayer::onMultiplayer
            )
        );

        button->setScale(0.65f);

        button->setPosition({
            size.width - 35.f,
            size.height / 2.f
        });

        if (auto menu = this->getChildByID("main-menu")) {
            menu->addChild(button);
        }

        return true;
    }

    void onMultiplayer(CCObject*) {
        CCDirector::get()->pushScene(
            createMultiplayerScene()
        );
    }
};
