#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto btnSprite = CCSprite::create("MainMenuButton.png"_spr);

        float targetSize = 54.0f;
        btnSprite->setScale(targetSize / btnSprite->getContentSize().width);

        auto myButton = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(MyMenuLayer::onMyButton)
        );
        myButton->setID("multiplayer-button"_spr);

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(myButton);
            menu->updateLayout();
        }

        return true;
    }

    void onMyButton(CCObject*) {
        FLAlertLayer::create(
            "MultiplayerGD",
            "Multiplayer menu coming soon!",
            "OK"
        )->show();
    }
};
