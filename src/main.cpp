#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// 1. Custom screen that opens when you tap the Multiplayer button
class MultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // Load and stretch your custom background to fill the whole screen
        auto bg = CCSprite::create("GDMenu/MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        // Add a standard GD Back button in the top-left corner
        auto backBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
            this,
            menu_selector(MultiplayerLayer::onBack)
        );
        auto menu = CCMenu::createWithItem(backBtn);
        menu->setPosition({25.f, winSize.height - 25.f});
        this->addChild(menu);

        // Optional title at the top
        auto title = CCLabelBMFont::create("Multiplayer", "goldFont.fnt");
        title->setPosition({winSize.width / 2, winSize.height - 30.f});
        this->addChild(title);

        this->setKeypadEnabled(true);
        return true;
    }

    void onBack(CCObject*) {
        CCDirector::sharedDirector()->replaceScene(
            CCTransitionFade::create(0.3f, MenuLayer::scene(false))
        );
    }

    void keyBackClicked() override {
        onBack(nullptr);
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

// 2. Hook MenuLayer to open MultiplayerLayer when your button is tapped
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
        CCDirector::sharedDirector()->replaceScene(
            CCTransitionFade::create(0.3f, MultiplayerLayer::scene())
        );
    }
};
