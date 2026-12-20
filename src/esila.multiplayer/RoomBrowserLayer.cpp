
#include <Geode/Geode.hpp>
#include "RoomBrowserLayer.hpp"

using namespace geode::prelude;

bool RoomBrowserLayer::init() {
    if (!CCLayer::init()) {
        return false;
    }

    auto size = CCDirector::get()->getWinSize();

    auto bg = CCLayerColor::create({30, 30, 60, 255});
    addChild(bg, -1);

    auto title = CCLabelBMFont::create(
        "ROOM BROWSER",
        "bigFont.fnt"
    );

    title->setPosition({
        size.width / 2.f,
        size.height * 0.75f
    });

    addChild(title);

    auto backMenu = CCMenu::create();
    backMenu->setPosition({0, 0});
    addChild(backMenu);

    auto back = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Back"),
        this,
        menu_selector(RoomBrowserLayer::onBack)
    );

    back->setPosition({
        size.width / 2.f,
        size.height * 0.15f
    });

    backMenu->addChild(back);

    return true;
}

void RoomBrowserLayer::onBack(CCObject*) {
    CCDirector::get()->popScene();
}

void RoomBrowserLayer::onRefresh(CCObject*) {
    // Room refresh will be implemented later.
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
