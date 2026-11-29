#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

class MultiplayerPopup : public geode::Popup<> {
protected:
    bool setup() override {
        auto winSize = m_mainLayer->getContentSize();

        // Hide default brown popup box so your custom cyan-to-purple background shows cleanly
        m_bgSprite->setVisible(false);

        // Load your background (with the globe & swords on it) to fill the screen
        auto fullSize = CCDirector::sharedDirector()->getWinSize();
        auto bg = CCSprite::create("GDMenu/MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(fullSize.width / bg->getContentSize().width);
            bg->setScaleY(fullSize.height / bg->getContentSize().height);
            m_mainLayer->addChild(bg, -1);
        }

        // Move the close/back button to the top-left corner of the screen
        if (m_closeBtn) {
            auto topLeft = m_mainLayer->convertToNodeSpace({25.f, fullSize.height - 25.f});
            m_closeBtn->setPosition(topLeft);
        }

        return true;
    }

public:
    static MultiplayerPopup* create() {
        auto ret = new MultiplayerPopup();
        if (ret && ret->initAnchored(440.f, 280.f)) {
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
