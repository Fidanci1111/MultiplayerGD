
#include <Geode/Geode.hpp>
#include "RoomBrowserLayer.hpp"
#include "CreateRoomLayer.hpp"

using namespace geode::prelude;

class MultiplayerHomeLayer : public CCLayer {
protected:
    void onPlay(CCObject*) {
        CCDirector::get()->pushScene(RoomBrowserLayer::scene());
    }

    void onCreate(CCObject*) {
        CCDirector::get()->pushScene(CreateRoomLayer::scene());
    }

    void onBack(CCObject*) {
        CCDirector::get()->popScene();
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        auto size = CCDirector::get()->getWinSize();

        auto bg = CCLayerColor::create({0, 110, 255, 255});
        addChild(bg, -10);

        auto title = CCLabelBMFont::create(
            "MULTIPLAYER",
            "bigFont.fnt"
        );

        title->setScale(0.9f);
        title->setPosition({
            size.width / 2.f,
            size.height * 0.78f
        });
        addChild(title);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu);

        auto play = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Play"),
            this,
            menu_selector(MultiplayerHomeLayer::onPlay)
        );

        play->setPosition({
            size.width / 2.f,
            size.height * 0.52f
        });
        menu->addChild(play);

        auto create = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Create"),
            this,
            menu_selector(MultiplayerHomeLayer::onCreate)
        );

        create->setPosition({
            size.width / 2.f,
            size.height * 0.37f
        });
        menu->addChild(create);

        auto backSprite = CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

        if (backSprite) {
            auto back = CCMenuItemSpriteExtra::create(
                backSprite,
                this,
                menu_selector(MultiplayerHomeLayer::onBack)
            );

            back->setPosition({
                25.f,
                size.height - 25.f
            });

            menu->addChild(back);
        }

        return true;
    }

public:
    static MultiplayerHomeLayer* create() {
        auto ret = new MultiplayerHomeLayer();

        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    static CCScene* scene() {
        auto scene = CCScene::create();
        scene->addChild(create());
        return scene;
    }
};

// This function is called by main.cpp
cocos2d::CCScene* createMultiplayerScene() {
    return MultiplayerHomeLayer::scene();
}
