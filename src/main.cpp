#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class GDMultiplayerLayer : public cocos2d::CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        // 1. Background image
        auto bg = cocos2d::CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu);

        // 2. Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(GDMultiplayerLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 3. "Play" button
        auto playSpr = cocos2d::CCSprite::create("Playbutton.png"_spr);
        if (playSpr) {
            playSpr->setScale(0.45f);
            auto playBtn = CCMenuItemSpriteExtra::create(
                playSpr,
                this,
                menu_selector(GDMultiplayerLayer::onPlay)
            );
            playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.64f});
            menu->addChild(playBtn);
        }

        // 4. "Create" button
        auto createSpr = cocos2d::CCSprite::create("Createbutton.png"_spr);
        if (createSpr) {
            createSpr->setScale(0.49f);
            auto createBtn = CCMenuItemSpriteExtra::create(
                createSpr,
                this,
                menu_selector(GDMultiplayerLayer::onCreate)
            );
            createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.24f});
            menu->addChild(createBtn);
        }

        // 5. Play your custom multiplayer music on loop
        auto songPath = Mod::get()->getResourcesDir() / "MultiplayerMusic.mp3";
        if (std::filesystem::exists(songPath)) {
            FMODAudioEngine::sharedEngine()->playMusic(
                geode::utils::string::pathToString(songPath),
                true,
                0.5f,
                0
            );
        }

        return true;
    }

    void onPlay(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Play", "Play button clicked!", "OK")->show();
    }

    void onCreate(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Create", "Create button clicked!", "OK")->show();
    }

    void onBack(cocos2d::CCObject* sender) {
        // Restore normal Geometry Dash menu music when leaving
        GameManager::sharedState()->playMenuMusic();
        cocos2d::CCDirector::get()->popScene();
    }

public:
    static GDMultiplayerLayer* create() {
        auto ret = new GDMultiplayerLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = cocos2d::CCSprite::create("MainMenuButton.png"_spr);
            if (spr) {
                geode::cocos::limitNodeSize(spr, {46.f, 46.f}, true, false);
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
        auto scene = cocos2d::CCScene::create();
        scene->addChild(GDMultiplayerLayer::create());
        cocos2d::CCDirector::get()->pushScene(scene);
    }
};
