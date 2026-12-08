#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// Custom Multiplayer Screen
class MultiplayerLayer : public CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // 1. Background image (MultiplayerBG.png)
        auto bg = CCSprite::create("esila.multiplayer/MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        // 2. Menu container for all buttons
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        // 3. Top-left Back button
        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(MultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 4. "Play" pill button (top-left, aligned with top half of globe)
        auto playSpr = CCSprite::create("esila.multiplayer/Playbutton.png"_spr);
        if (playSpr) {
            playSpr->setScale(0.45f);
            auto playBtn = CCMenuItemSpriteExtra::create(
                playSpr,
                this,
                menu_selector(MultiplayerLayer::onPlay)
            );
            playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.64f});
            menu->addChild(playBtn);
        }

        // 5. "Create" pill button (bottom-left, aligned with bottom half of globe)
        auto createSpr = CCSprite::create("esila.multiplayer/Createbutton.png"_spr);
        if (createSpr) {
            createSpr->setScale(0.45f);
            auto createBtn = CCMenuItemSpriteExtra::create(
                createSpr,
                this,
                menu_selector(MultiplayerLayer::onCreate)
            );
            createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.24f});
            menu->addChild(createBtn);
        }

        this->setKeypadEnabled(true);
        return true;
    }

    void onPlay(CCObject* sender) {
        FLAlertLayer::create("Play", "Play button clicked!", "OK")->show();
    }

    void onCreate(CCObject* sender) {
        FLAlertLayer::create("Create", "Create button clicked!", "OK")->show();
    }

    void onBack(CCObject* sender) {
        CCDirector::sharedDirector()->replaceScene(
            CCTransitionFade::create(0.5f, MenuLayer::scene(false))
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
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(MultiplayerLayer::create());
        return scene;
    }
};

// Hook into the main menu to add your Multiplayer button
class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            auto spr = CCSprite::create("esila.multiplayer/MainMenuButton.png"_spr);
            if (spr) {
                // Adjust scale if needed when you're ready to resize it
                spr->setScale(1.0f);
                auto btn = CCMenuItemSpriteExtra::create(
                    spr,
                    this,
                    menu_selector(MyMenuLayer::onMultiplayer)
                );
                btn->setID("multiplayer-button"_spr);
                menu->addChild(btn);
                menu->updateLayout();
            }
        }

        return true;
    }

    void onMultiplayer(CCObject* sender) {
        CCDirector::sharedDirector()->replaceScene(
            CCTransitionFade::create(0.5f, MultiplayerLayer::scene())
        );
    }
};
