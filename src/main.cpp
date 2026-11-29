#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class MultiplayerPopup : public geode::Popup {
protected:
    bool init() {
        if (!Popup::init(440.f, 280.f)) {
            return false;
        }

        // Hide the default brown popup box so your custom cyan-to-purple background shows cleanly
        if (m_bgSprite) {
            m_bgSprite->setVisible(false);
        }

        // Load your background (with the globe & swords on it) to fill the whole screen
        auto fullSize = CCDirector::sharedDirector()->getWinSize();
        auto layerSize = m_mainLayer->getContentSize();
        auto bg = CCSprite::create("GDMenu/MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(layerSize / 2);
            bg->setScaleX(fullSize.width / bg->getContentSize().width);
            bg->setScaleY(fullSize.height / bg->getContentSize().height);
            m_mainLayer->addChild(bg, -1);
        }

        // Move the close button to the top-left corner of the screen
        if (m_closeBtn) {
            auto topLeft = m_mainLayer->convertToNodeSpace({25.f, fullSize.height - 25.f});
            m_closeBtn->setPosition(topLeft);
        }

        return true;
    }

public:
    static MultiplayerPopup* create() {
        auto ret = new MultiplayerPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto btnSprite = CCSprite::create("GDMenu/MainMenuButton.png"_spr);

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
        MultiplayerPopup::create()->show();
    }
};
