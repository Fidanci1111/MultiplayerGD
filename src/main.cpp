#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class MultiplayerLayer : public cocos2d::CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        // 1. Background image
        auto bg = cocos2d::CCSprite::create("esila.multiplayer/MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        // 2. Menu container
        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        // 3. Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(MultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 4. "Play" pill button
        auto playSpr = cocos2d::CCSprite::create("esila.multiplayer/Playbutton.png"_spr);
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

        // 5. "Create" pill button
        auto createSpr = cocos2d::CCSprite::create("esila.multiplayer/Createbutton.png"_spr);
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

    void onPlay(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Play", "Play button clicked!", "OK")->show();
    }

    void onCreate(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Create", "Create button clicked!", "OK")->show();
    }

    void onBack(cocos2d::CCObject* sender) {
        cocos2d::CCDirector::get()->replaceScene(
            cocos2d::CCTransitionFade::create(0.5f, MenuLayer::scene(false))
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

    static cocos2d::CCScene* scene() {
        auto scene = cocos2d::CCScene::create();
        scene->addChild(MultiplayerLayer::create());
        return scene;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = cocos2d::CCSprite::create("esila.multiplayer/MainMenuButton.png"_spr);
            if (spr) {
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

    void onMultiplayer(cocos2d::CCObject* sender) {
        cocos2d::CCDirector::get()->replaceScene(
            cocos2d::CCTransitionFade::create(0.5f, MultiplayerLayer::scene())
        );
    }
};
