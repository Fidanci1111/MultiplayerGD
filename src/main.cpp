
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class GDMultiplayerLayer : public cocos2d::CCLayer {
protected:
    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();

        // Background
        auto bg = CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            addChild(bg, -1);
        }

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu);

        // Back button
        auto backSpr = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

        if (backSpr) {
            auto backBtn = CCMenuItemSpriteExtra::create(
                backSpr, this,
                menu_selector(GDMultiplayerLayer::onBack)
            );
            backBtn->setPosition({
                25.f, winSize.height - 25.f
            });
            menu->addChild(backBtn);
        }

        // Play button
        auto playSpr = CCSprite::create("Playbutton.png"_spr);
        if (playSpr) {
            playSpr->setScale(0.45f);
            auto playBtn = CCMenuItemSpriteExtra::create(
                playSpr, this,
                menu_selector(GDMultiplayerLayer::onPlay)
            );
            playBtn->setPosition({
                winSize.width * 0.28f,
                winSize.height * 0.64f
            });
            menu->addChild(playBtn);
        }

        // Create button
        auto createSpr = CCSprite::create("Createbutton.png"_spr);
        if (createSpr) {
            createSpr->setScale(0.45f);
            auto createBtn = CCMenuItemSpriteExtra::create(
                createSpr, this,
                menu_selector(GDMultiplayerLayer::onCreate)
            );
            createBtn->setPosition({
                winSize.width * 0.28f,
                winSize.height * 0.24f
            });
            menu->addChild(createBtn);
        }

        return true;
    }

    void onPlay(CCObject*) {
        FLAlertLayer::create(
            "Play", "Play button clicked!", "OK"
        )->show();
    }

    void onCreate(CCObject*) {
        FLAlertLayer::create(
            "Create", "Create button clicked!", "OK"
        )->show();
    }

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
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

        auto menu = this->getChildByID("bottom-menu");

        if (menu) {
            auto spr = CCSprite::create("MainMenuButton.png"_spr);

            if (spr) {
                spr->setScale(0.65f);

                auto btn = CCMenuItemSpriteExtra::create(
                    spr,
                    this,
                    menu_selector(MyMenuLayer::onMultiplayer)
                );

                btn->setID("multiplayer-button");
                menu->addChild(btn);
                menu->updateLayout();
            } else {
                log::error("Could not load MainMenuButton.png");
            }
        } else {
            log::error("Could not find bottom-menu");
        }

        return true;
    }

    void onMultiplayer(CCObject*) {
        auto scene = CCScene::create();
        scene->addChild(GDMultiplayerLayer::create());
        CCDirector::get()->pushScene(scene);
    }
};
