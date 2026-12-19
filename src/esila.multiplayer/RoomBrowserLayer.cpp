#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include "RoomBrowserLayer.hpp"

using namespace geode::prelude;

// Replace with your real Render URL.
static const std::string SERVER_URL =
    "https://YOUR-SERVER.onrender.com";

bool RoomBrowserLayer::init() {
    if (!CCLayer::init()) return false;

    auto size = CCDirector::get()->getWinSize();

    auto bg = CCLayerColor::create(
        {0, 110, 255, 255}
    );
    addChild(bg, -10);

    auto title = CCLabelBMFont::create(
        "PLAYER'S ROOM",
        "bigFont.fnt"
    );
    title->setPosition({
        size.width / 2.f,
        size.height - 35.f
    });
    title->setScale(0.8f);
    addChild(title);

    auto empty = CCLabelBMFont::create(
        "NO ROOMS FOUND",
        "bigFont.fnt"
    );
    empty->setPosition({
        size.width / 2.f,
        size.height / 2.f
    });
    empty->setScale(0.6f);
    addChild(empty);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    addChild(menu);

    auto backSprite =
        CCSprite::createWithSpriteFrameName(
            "GJ_arrow_01_001.png"
        );

    if (backSprite) {
        auto back = CCMenuItemSpriteExtra::create(
            backSprite,
            this,
            menu_selector(RoomBrowserLayer::onBack)
        );
        back->setPosition({
            25.f,
            size.height - 25.f
        });
        menu->addChild(back);
    }

    return true;
}

void RoomBrowserLayer::onBack(CCObject*) {
    CCDirector::get()->popScene();
}

RoomBrowserLayer* RoomBrowserLayer::create() {
    auto ret = new RoomBrowserLayer();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* RoomBrowserLayer::scene() {
    auto scene = CCScene::create();
    scene->addChild(create());
    return scene;
}
