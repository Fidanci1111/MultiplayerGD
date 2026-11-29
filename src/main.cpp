#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        // Load your sprite (Geode automatically adds your mod ID prefix)
        auto btnSprite = CCSprite::create("MainMenuButton.jpg"_spr);
        
        // Fallback just in case the image fails to load so the game doesn't crash
        if (!btnSprite) {
            btnSprite = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        }

        // Scale the image down if it's large so it fits nicely with other menu buttons
        btnSprite->setScale(0.5f);

        auto myButton = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(MyMenuLayer::onMyButton)
        );
        myButton->setID("multiplayer-button"_spr);

        // Add the button to the bottom row of buttons (requires geode.node-ids)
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
