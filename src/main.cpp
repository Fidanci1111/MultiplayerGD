#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/utils/web.hpp>
#include <matjson.hpp>
#include <algorithm>
#include <ctime>

using namespace geode::prelude;

static const std::string SERVER_URL = "https://onrender.com";

struct RoomInfo {
    std::string id;
    std::string playerName;
    std::string levelName;
    int levelID = 1;
    int cubeID = 1;
    int color1 = 0;
    int color2 = 3;
};

static std::vector<RoomInfo> g_localRooms;

static void addStripedBackground(cocos2d::CCLayer* layer) {
    auto winSize = cocos2d::CCDirector::get()->getWinSize();
    std::vector<cocos2d::ccColor4B> stripeColors = {
        {0, 225, 255, 255}, {0, 175, 255, 255}, {0, 110, 255, 255},
        {15, 50, 235, 255}, {75, 20, 240, 255}, {120, 15, 245, 255},
        {155, 15, 250, 255}
    };
    float stripeHeight = winSize.height / stripeColors.size();
    for (size_t i = 0; i < stripeColors.size(); ++i) {
        auto stripe = cocos2d::CCLayerColor::create(stripeColors[i], winSize.width, stripeHeight + 1.f);
        stripe->setPosition({0.f, winSize.height - (i + 1) * stripeHeight});
        layer->addChild(stripe, -2);
        if (i > 0) {
            auto line = cocos2d::CCLayerColor::create({180, 220, 255, 90}, winSize.width, 1.f);
            line->setPosition({0.f, winSize.height - i * stripeHeight});
            layer->addChild(line, -1);
        }
    }
}

class CreateRoomLayer : public cocos2d::CCLayer {
protected:
    int m_selectedLevelID = 1;
    std::string m_selectedLevelName = "Stereo Madness";
    cocos2d::CCLabelBMFont* m_levelLabel = nullptr;
    cocos2d::CCLayerColor* m_loadingOverlay = nullptr;
    TaskHolder<web::WebResponse> m_createListener;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = cocos2d::CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backBtn = CCMenuItemSpriteExtra::create(
            cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
            this, menu_selector(CreateRoomLayer::onBack)
