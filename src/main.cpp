#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

// Helper: Automatically finds your asset whether it is in resources/ or resources/esila.multiplayer/
static std::string resolveModResource(const std::string& filename) {
    auto utils = CCFileUtils::sharedFileUtils();

    std::string nestedPath = fmt::format("{}/esila.multiplayer/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(nestedPath.c_str(), false) != nestedPath) {
        return nestedPath;
    }

    std::string directPath = fmt::format("{}/{}", Mod::get()->getID(), filename);
    if (utils->fullPathForFilename(directPath.c_str(), false) != directPath) {
        return directPath;
    }

    return directPath;
}

class VersusLayer : public CCLayer {
protected:
    CCNode* m_lobbyContainer = nullptr;
    CCNode* m_roomsContainer = nullptr;
    CCNode* m_emptyContainer = nullptr;

    // Draws the 7 cyan-to-purple stripes to hide the globe on sub-screens
    CCNode* createCleanStripedBG(CCSize winSize) {
        auto bgNode = CCNode::create();
        ccColor4B stripeColors[7] = {
            {153, 0,   255, 255}, // Bottom: bright purple
            {120, 0,   255, 255}, // Violet
            {75,  0,   255, 255}, // Indigo
            {10,  20,  255, 255}, // Deep blue
            {0,   110, 255, 255}, // Medium blue
            {0,   180, 255, 255}, // Sky blue
            {0,   255, 255, 255}  // Top: bright cyan
        };

        float stripeHeight = winSize.height / 7.0f;
        for (int i = 0; i < 7; i++) {
            auto stripe = CCLayerColor::create(stripeColors[i], winSize.width, stripeHeight + 1.f);
            stripe->setPosition({0.f, i * stripeHeight});
            bgNode->addChild(stripe);
        }
        return bgNode;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // 1. Top-Left Green Back Button (Always visible)
        auto backMenu = CCMenu::create();
        backMenu->setPosition({0, 0});
        auto backBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"),
            this, menu_selector(VersusLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        backMenu->addChild(backBtn);
        this->addChild(backMenu, 20);

        // ==========================================
        // VIEW 1: LOBBY (MultiplayerBG.png with globe + Play/Create)
        // ==========================================
        m_lobbyContainer = CCNode::create();
        this->addChild(m_lobbyContainer, 1);

        auto lobbyBG = CCSprite::create(resolveModResource("MultiplayerBG.png").c_str());
        if (lobbyBG) {
            lobbyBG->setPosition(winSize / 2);
            lobbyBG->setScaleX(winSize.width / lobbyBG->getContentWidth());
            lobbyBG->setScaleY(winSize.height / lobbyBG->getContentHeight());
            m_lobbyContainer->addChild(lobbyBG, -1);
        }

        auto lobbyMenu = CCMenu::create();
        lobbyMenu->setPosition({0, 0});
        m_lobbyContainer->addChild(lobbyMenu);

        // Play Button
        auto playSpr = CCSprite::create(resolveModResource("Playbutton.png").c_str());
        if (playSpr) {
            auto playBtn = CCMenuItemSpriteExtra::create(
                playSpr, this, menu_selector(VersusLayer::onPlay)
            );
            playBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.65f});
            lobbyMenu->addChild(playBtn);
        }

        // Create Button
        auto createSpr = CCSprite::create(resolveModResource("Createbutton.png").c_str());
        if (createSpr) {
            auto createBtn = CCMenuItemSpriteExtra::create(
                createSpr, this, menu_selector(VersusLayer::onCreate)
            );
            createBtn->setPosition({winSize.width * 0.28f, winSize.height * 0.28f});
            lobbyMenu->addChild(createBtn);
        }

        // ==========================================
        // VIEW 2: ROOM LIST (Clean stripes, NO globe, NO Play/Create)
        // ==========================================
        m_roomsContainer = CCNode::create();
        m_roomsContainer->setVisible(false);
        this->addChild(m_roomsContainer, 2);
        m_roomsContainer->addChild(createCleanStripedBG(winSize), -1);

        auto createRoomCard = [&](float yPos, std::string title, std::string levelName) {
            auto card = CCLayerColor::create({255, 255, 255, 255}, 360.f, 68.f);
            card->ignoreAnchorPointForPosition(false);
            card->setAnchorPoint({0.5f, 0.5f});
            card->setPosition({winSize.width / 2, yPos});
            m_roomsContainer->addChild(card);

            auto icon = SimplePlayer::create(1);
            icon->setColor({0, 255, 0});
            icon->setSecondColor({0, 255, 255});
            icon->setPosition({42.f, 34.f});
            icon->setScale(1.1f);
            card->addChild(icon);

            auto nameLabel = CCLabelBMFont::create(title.c_str(), "bigFont.fnt");
            nameLabel->setColor({0, 0, 0});
            nameLabel->setAnchorPoint({0.f, 0.5f});
            nameLabel->setScale(0.65f);
            nameLabel->setPosition({95.f, 44.f});
            card->addChild(nameLabel);

            auto lvlLabel = CCLabelBMFont::create(levelName.c_str(), "chatFont.fnt");
            lvlLabel->setColor({0, 0, 0});
            lvlLabel->setAnchorPoint({0.f, 0.5f});
            lvlLabel->setScale(0.85f);
            lvlLabel->setPosition({95.f, 20.f});
            card->addChild(lvlLabel);
        };

        createRoomCard(winSize.height * 0.72f, "Player's room", "(Level: stereo madness)");
        createRoomCard(winSize.height * 0.45f, "Player's room", "(Level: stereo madness)");

        // Cyan Down-Arrow Button at the bottom
        auto roomsMenu = CCMenu::create();
        roomsMenu->setPosition({0, 0});
        auto downSpr = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png");
        downSpr->setColor({0, 220, 255});
        downSpr->setScale(1.5f);
        auto downBtn = CCMenuItemSpriteExtra::create(
            downSpr, this, menu_selector(VersusLayer::onScrollDown)
        );
        downBtn->setPosition({winSize.width / 2, 32.f});
        roomsMenu->addChild(downBtn);
        m_roomsContainer->addChild(roomsMenu);

        // ==========================================
        // VIEW 3: NO ROOMS / NO INTERNET (Clean stripes, NO globe)
        // ==========================================
        m_emptyContainer = CCNode::create();
        m_emptyContainer->setVisible(false);
        this->addChild(m_emptyContainer, 3);
        m_emptyContainer->addChild(createCleanStripedBG(winSize), -1);

        auto emptyLabel = CCLabelBMFont::create(
            "NO ROOMS WERE CREATED\nOR YOU HAVE NO INTERNET",
            "bigFont.fnt"
        );
        emptyLabel->setAlignment(kCCTextAlignmentCenter);
        emptyLabel->setScale(0.65f);
        emptyLabel->setPosition(winSize / 2);
        m_emptyContainer->addChild(emptyLabel);

        this->setKeypadEnabled(true);
        return true;
    }

    void onPlay(CCObject*) {
        m_lobbyContainer->setVisible(false);
        m_emptyContainer->setVisible(false);
        m_roomsContainer->setVisible(true);
    }

    void onCreate(CCObject*) {
        m_lobbyContainer->setVisible(false);
        m_roomsContainer->setVisible(false);
        m_emptyContainer->setVisible(true);
    }

    void onScrollDown(CCObject*) {
        m_roomsContainer->setVisible(false);
        m_emptyContainer->setVisible(true);
    }

    void onBack(CCObject*) {
        if (!m_lobbyContainer->isVisible()) {
            m_roomsContainer->setVisible(false);
            m_emptyContainer->setVisible(false);
            m_lobbyContainer->setVisible(true);
        } else {
            GameManager::sharedState()->fadeInMenuMusic();
            CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
        }
    }

    void keyBackClicked() override {
        this->onBack(nullptr);
    }

public:
    static VersusLayer* create() {
        auto ret = new VersusLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ==========================================
// MAIN MENU HOOK (Adds the green VERSUS button)
// ==========================================
class $modify(MyMenuLayer, MenuLayer) {
    bool init() override {
        if (!MenuLayer::init()) return false;

        auto btnSpr = CCSprite::create(resolveModResource("MainMenuButton.png").c_str());

        if (!btnSpr || btnSpr->getContentSize().width <= 2.f) {
            btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
            btnSpr->setScale(0.45f);
        } else {
            float targetSize = 48.f;
            float scale = targetSize / std::max(btnSpr->getContentWidth(), btnSpr->getContentHeight());
            btnSpr->setScale(scale);
        }

        auto mpBtn = CCMenuItemSpriteExtra::create(
            btnSpr,
            this,
            menu_selector(MyMenuLayer::onMultiplayerBtn)
        );
        mpBtn->setID("multiplayer-button"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(mpBtn);
            bottomMenu->updateLayout();
        } else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto menu = CCMenu::createWithItem(mpBtn);
            menu->setPosition({winSize.width - 45.f, 45.f});
            this->addChild(menu, 10);
        }

        return true;
    }

    void onMultiplayerBtn(CCObject*) {
        FMODAudioEngine::sharedEngine()->playMusic(
            resolveModResource("MultiplayerMusic.mp3").c_str(),
            true,
            0.5f,
