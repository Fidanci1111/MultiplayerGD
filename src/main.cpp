#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Custom Layer for your Multiplayer screen
class MultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // 1. Load your custom background using _spr
        auto bg = CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            // Scale background to fill the screen
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        // 2. Add a back button to return to MenuLayer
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
        CCDirector::sharedDirector()->popSceneWithTransition(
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

// Hook into the main menu to add your custom button
class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        // 3. Load your custom button sprite using _spr
        auto btnSpr = CCSprite::create("MainMenuButton.png"_spr);

        auto myButton = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(MyMenuLayer::onMultiplayerButton)
        );
        myButton->setID("multiplayer-button"_spr);

        // Add it to the bottom menu bar (requires geode.node-ids)
        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(myButton);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onMultiplayerButton(CCObject*) {
        CCDirector::sharedDirector()->pushScene(
            CCTransitionFade::create(0.5f, MultiplayerLayer::scene())
        );
    }
};
