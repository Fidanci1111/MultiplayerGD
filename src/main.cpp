#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class MultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        auto bg = CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        auto backBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
            this,
            menu_selector(MultiplayerLayer::onBack)
        );

        auto menu = CCMenu::create();
        menu->addChild(backBtn);
        menu->setPosition({25.f, winSize.height - 25.f});
        this->addChild(menu);

        this->setKeypadEnabled(true);
        return true;
    }

    void onBack(CCObject*) {
        CCDirector::get()->popSceneWithTransition(
            0.5f, PopTransition::kPopTransitionFade
        );
    }

    void keyBackClicked() override {
        this->onBack(nullptr);
    }

public:
    static MultiplayerLayer* create() {
        auto ret = new MultiplayerLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(MultiplayerLayer::create());
        return scene;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        auto btnSpr = CCSprite::create("MainMenuButton.png"_spr);

        auto myButton = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(MyMenuLayer::onMultiplayerButton)
        );
        myButton->setID("multiplayer-button"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(myButton);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onMultiplayerButton(CCObject*) {
        CCDirector::get()->pushScene(
            CCTransitionFade::create(0.5f, MultiplayerLayer::scene())
        );
    }
};
