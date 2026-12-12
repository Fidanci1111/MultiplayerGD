#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

struct RoomInfo {
    std::string playerName;
    std::string levelName;
    int cubeID;
    int color1;
    int color2;
};

// Full-screen Room List Layer matching your exact mockup
class RoomBrowserLayer : public cocos2d::CCLayer {
protected:
    geode::ScrollLayer* m_scroll = nullptr;

    bool init() override {
        if (!CCLayer::init()) return false;

        auto winSize = cocos2d::CCDirector::get()->getWinSize();

        // 1. Same cyan-to-purple striped background
        auto bg = cocos2d::CCSprite::create("MultiplayerBG.png"_spr);
        if (bg) {
            bg->setPosition(winSize / 2);
            bg->setScaleX(winSize.width / bg->getContentSize().width);
            bg->setScaleY(winSize.height / bg->getContentSize().height);
            this->addChild(bg, -1);
        }

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({0, 0});
        this->addChild(menu, 5);

        // 2. Top-left Back button
        auto backSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        auto backBtn = CCMenuItemSpriteExtra::create(
            backSpr,
            this,
            menu_selector(RoomBrowserLayer::onBack)
        );
        backBtn->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(backBtn);

        // 3. Scrollable list area in the center of the screen
        float listWidth = 370.f;
        float listHeight = 190.f;
        m_scroll = geode::ScrollLayer::create({listWidth, listHeight});
        m_scroll->setPosition({(winSize.width - listWidth) / 2.f, winSize.height * 0.27f});
        this->addChild(m_scroll, 2);

        // Example rooms (can hold as many rooms as you add!)
        std::vector<RoomInfo> rooms = {
            {"Player's room", "stereo madness", 1, 12, 3},
            {"Player's room", "stereo madness", 1, 12, 3},
            {"EsilaGD's room", "back on track", 4, 17, 12}
        };

        float cardWidth = 360.f;
        float cardHeight = 76.f;
        float spacing = 14.f;
        float totalHeight = std::max(listHeight, rooms.size() * (cardHeight + spacing));
        m_scroll->m_contentLayer->setContentSize({listWidth, totalHeight});

        // Menu inside scroll layer so tapping any white card joins that room
        auto cardMenu = cocos2d::CCMenu::create();
        cardMenu->setPosition({0.f, 0.f});
        m_scroll->m_contentLayer->addChild(cardMenu);

        for (size_t i = 0; i < rooms.size(); ++i) {
            const auto& room = rooms[i];

            // White rounded rectangle card
            auto cardSpr = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
            cardSpr->setColor({245, 245, 245});
            cardSpr->setContentSize({cardWidth, cardHeight});

            // Player cube icon on the left
            auto playerIcon = SimplePlayer::create(room.cubeID);
            auto gm = GameManager::get();
            playerIcon->setColor(gm->colorForIdx(room.color1));
            playerIcon->setSecondColor(gm->colorForIdx(room.color2));
            playerIcon->setScale(1.45f);
            playerIcon->setPosition({46.f, cardHeight / 2.f});
            cardSpr->addChild(playerIcon);

            // Bold "Player's room" title
            auto titleLabel = cocos2d::CCLabelBMFont::create(room.playerName.c_str(), "bigFont.fnt");
            titleLabel->setColor({0, 0, 0});
            titleLabel->setScale(0.68f);
            titleLabel->setAnchorPoint({0.f, 0.5f});
            titleLabel->setPosition({105.f, cardHeight * 0.64f});
            cardSpr->addChild(titleLabel);

            // "(Level: stereo madness)" subtitle
            std::string levelStr = "(Level: " + room.levelName + ")";
            auto levelLabel = cocos2d::CCLabelBMFont::create(levelStr.c_str(), "bigFont.fnt");
            levelLabel->setColor({20, 20, 20});
            levelLabel->setScale(0.40f);
            levelLabel->setAnchorPoint({0.f, 0.5f});
            levelLabel->setPosition({105.f, cardHeight * 0.28f});
            cardSpr->addChild(levelLabel);

            // Make the entire white card tappable
            auto cardBtn = CCMenuItemSpriteExtra::create(
                cardSpr,
                this,
                menu_selector(RoomBrowserLayer::onSelectRoom)
            );
            cardBtn->setTag(static_cast<int>(i));
            float yPos = totalHeight - (i + 1) * (cardHeight + spacing) + (cardHeight / 2.f) + (spacing / 2.f);
            cardBtn->setPosition({listWidth / 2.f, yPos});
            cardMenu->addChild(cardBtn);
        }

        m_scroll->moveToTop();

        // 4. Cyan down-arrow scroll button at the bottom center
        auto downSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_arrow_02_001.png");
        if (downSpr) {
            downSpr->setRotation(-90.f);
            downSpr->setColor({0, 215, 255});
            downSpr->setScale(0.85f);
            auto downBtn = CCMenuItemSpriteExtra::create(
                downSpr,
                this,
                menu_selector(RoomBrowserLayer::onScrollDown)
            );
            downBtn->setPosition({winSize.width / 2.f, 28.f});
            menu->addChild(downBtn);
        }

        return true;
    }

    void onSelectRoom(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Joining Room", "Connecting to Player's room...", "OK")->show();
    }

    void onScrollDown(cocos2d::CCObject* sender) {
        if (!m_scroll) return;
        float currentY = m_scroll->m_contentLayer->getPositionY();
        float nextY = std::min(0.f, currentY + 90.f);
        m_scroll->m_contentLayer->setPositionY(nextY);
    }

    void onBack(cocos2d::CCObject* sender) {
        cocos2d::CCDirector::get()->popScene();
    }

public:
    static RoomBrowserLayer* create() {
        auto ret = new RoomBrowserLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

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

        // 3. "Play" button -> opens RoomBrowserLayer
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

        // 5. Stop menu music & play custom song (checks both resource paths)
        auto fmod = FMODAudioEngine::get();
        fmod->stopAllMusic(true);

        auto path1 = Mod::get()->getResourcesDir() / "esila.multiplayer" / "MultiplayerMusic.mp3";
        auto path2 = Mod::get()->getResourcesDir() / "MultiplayerMusic.mp3";

        std::error_code ec;
        if (asp::fs::exists(path1, ec)) {
            fmod->playMusic(path1.string(), true, 0.5f, 0);
        } else if (asp::fs::exists(path2, ec)) {
            fmod->playMusic(path2.string(), true, 0.5f, 0);
        }

        return true;
    }

    void onPlay(cocos2d::CCObject* sender) {
        auto scene = cocos2d::CCScene::create();
        scene->addChild(RoomBrowserLayer::create());
        cocos2d::CCDirector::get()->pushScene(scene);
    }

    void onCreate(cocos2d::CCObject* sender) {
        FLAlertLayer::create("Create", "Create button clicked!", "OK")->show();
    }

    void onBack(cocos2d::CCObject* sender) {
        GameManager::get()->playMenuMusic();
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
