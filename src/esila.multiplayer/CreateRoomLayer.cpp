
#include <Geode/Geode.hpp>
#include "CreateRoomLayer.hpp"

using namespace geode::prelude;

bool CreateRoomLayer::init() {
    if (!CCLayer::init()) {
        return false;
    }

    auto size = CCDirector::get()->getWinSize();

    auto bg = CCLayerColor::create({35, 45, 75, 255});
    addChild(bg, -1);

    auto title = CCLabelBMFont::create(
        "CREATE ROOM",
        "bigFont.fnt"
    );

    title->setPosition({
        size.width / 2.f,
        size.height * 0.75f
    });

    addChild(title);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    addChild(menu);

    auto back = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Back"),
        this,
        menu_selector(CreateRoomLayer::onBack)
    );

    back->setPosition({
        size.width / 2.f,
        size.height * 0.15f
    });

    menu->addChild(back);

    return true;
}

void CreateRoomLayer::onBack(CCObject*) {
    CCDirector::get()->popScene();
}

CreateRoomLayer* CreateRoomLayer::create() {
    auto ret = new CreateRoomLayer();

    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }

    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* CreateRoomLayer::scene() {
    auto scene = CCScene::create();
    scene->addChild(create());
    return scene;
}
