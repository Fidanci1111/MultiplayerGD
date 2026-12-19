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

static void addStripedBackground(CCLayer* layer) {
    auto winSize = CCDirector::get()->getWinSize();
    std::vector<ccColor4B> stripeColors = {
        {0, 225, 255, 255}, {0, 175, 255, 255}, {0, 110, 255, 255},
        {15, 50, 235, 255}, {75, 20, 240, 255}, {120, 15, 245, 255},
        {155, 15, 250, 255}
    };
    float stripeHeight = winSize.height / stripeColors.size();
    for (size_t i = 0; i < stripeColors.size(); ++i) {
        auto stripe = CCLayerColor::create(stripeColors[i], winSize.width, stripeHeight + 1.f);
        stripe->setPosition({0.f, winSize.height - (i + 1) * stripeHeight});
        layer->addChild(stripe, -2);
        if (i > 0) {
            auto line = CCLayerColor::create({180, 220, 255, 90}, winSize.width, 1.f);
            line->setPosition({0.f, winSize.height - i * stripeHeight});
            layer->addChild(line, -1);
        }
    }
}

class CreateRoomLayer : public CCLayer {
protected:
    int m_selectedLevelID = 1;
    std::string m_selectedLevelName = "Stereo Madness";
    CCLabelBMFont* m_levelLabel = nullptr;
    CCLayerColor* m_loadingOverlay = nullptr;
    TaskHolder<web::WebResponse> m_createListener;

    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = CCDirector::get()->getWinSize();
        addStripedBackground(this);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(CreateRoomLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        auto title = CCL
