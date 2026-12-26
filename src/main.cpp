#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <deque>
#include <vector>
#include <string>
#include <algorithm>

using namespace geode::prelude;

struct MainLevelInfo { int id; std::string name; };
struct GhostFrame { CCPoint pos; float rot; IconType mode; bool isWave; };

static bool g_isMultiplayerMatch = false;

static std::string resolveModResource(const std::string& f) {
    auto p = Mod::get()->getResourcesDir() / f;
    return p.exists() ? fmt::format("{}", p) : f;
}

static CCLayer* createCleanStripedBG(CCSize s) {
    auto bg = CCLayer::create();
    ccColor3B c[7] = {{0,255,255},{0,200,255},{0,140,255},{0,50,255},{70,0,255},{130,0,255},{180,0,255}};
    float h = s.height / 7.f;
    for (int i = 0; i < 7; i++) {
        auto st = CCLayerColor::create({c[i].r, c[i].g, c[i].b, 255}, s.width, h + 1.f);
        st->setPosition({0.f, s.height - (i + 1) * h}); bg->addChild(st);
    }
    return bg;
}

class $modify(MpPlayLayer, PlayLayer) {
    struct Fields {
        SimplePlayer* remoteIcon = nullptr;
        CCMotionStreak* regularTrail = nullptr;
        HardStreak* waveTrail = nullptr;
        std::deque<GhostFrame> history;
        IconType lastMode = IconType::Cube;
        bool wasWave = false;
    };

    IconType getCurrentMode(PlayerObject* p) {
        if (p->m_isShip) return IconType::Ship;
        if (p->m_isBall) return IconType::Ball;
        if (p->m_isBird) return IconType::Ufo;
        if (p->m_isDart) return IconType::Wave;
        if (p->m_isRobot) return IconType::Robot;
        if (p->m_isSpider) return IconType::Spider;
        if (p->m_isSwing) return IconType::Swing;
        return IconType::Cube;
    }

    int frameForMode(GameManager* gm, IconType m) {
        switch (m) {
            case IconType::Ship: return gm->getPlayerShip();
            case IconType::Ball: return gm->getPlayerBall();
            case IconType::Ufo: return gm->getPlayerBird();
            case IconType::Wave: return gm->getPlayerDart();
            case IconType::Robot: return gm->getPlayerRobot();
            case IconType::Spider: return gm->getPlayerSpider();
            case IconType::Swing: return gm->getPlayerSwing();
            default: return gm->getPlayerFrame();
        }
    }

    bool init(GJGameLevel* lvl, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(lvl, useReplay, dontCreateObjects)) return false;
        if (!g_isMultiplayerMatch || !m_objectLayer) return true;

        auto gm = GameManager::sharedState();
        auto c1 = gm->colorForIdx(gm->getPlayerColor2());
        auto c2 = gm->colorForIdx(gm->getPlayerColor());

        m_fields->remoteIcon = SimplePlayer::create(gm->getPlayerFrame());
        m_fields->remoteIcon->setColor(c1); m_fields->remoteIcon->setSecondColor(c2);
        m_fields->remoteIcon->setOpacity(200);
        m_objectLayer->addChild(m_fields->remoteIcon, 10);

        m_fields->regularTrail = CCMotionStreak::create(0.3f, 3.f, 10.f, c1, "streak_01_001.png");
        m_objectLayer->addChild(m_fields->regularTrail, 9);

        m_fields->waveTrail = HardStreak::create();
        m_fields->waveTrail->setColor(c1);
        m_objectLayer->addChild(m_fields->waveTrail, 9);
        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!g_isMultiplayerMatch || !m_player1 || !m_fields->remoteIcon) return;

        IconType curMode = getCurrentMode(m_player1);
        m_fields->history.push_back({m_player1->getPosition(), m_player1->getRotation(), curMode, m_player1->m_isDart});
        if (m_fields->history.size() > 18) {
            auto f = m_fields->history.front(); m_fields->history.pop_front();
            if (f.mode != m_fields->lastMode) {
                m_fields->lastMode = f.mode;
                m_fields->remoteIcon->updatePlayerFrame(frameForMode(GameManager::sharedState(), f.mode), f.mode);
            }
            m_fields->remoteIcon->setPosition(f.pos);
            m_fields->remoteIcon->setRotation(f.rot);
            m_fields->regularTrail->setPosition(f.pos);

            if (f.isWave) {
                if (!m_fields->wasWave) m_fields->waveTrail->reset();
                m_fields->waveTrail->addPoint(f.pos);
            } else if (m_fields->wasWave) {
                m_fields->waveTrail->stopStroke();
            }
            m_fields->wasWave = f.isWave;
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        if (!g_isMultiplayerMatch || !m_fields->remoteIcon) return;
        m_fields->history.clear();
        if (m_fields->regularTrail) m_fields->regularTrail->reset();
        if (m_fields->waveTrail) { m_fields->waveTrail->stopStroke(); m_fields->waveTrail->reset(); }
        m_fields->wasWave = false;
    }
};

class VersusLayer : public CCLayer {
protected:
    CCNode *m_lobbyContainer = nullptr, *m_roomsContainer = nullptr, *m_waitContainer = nullptr;
    CCNode *m_createRoomContainer = nullptr, *m_levelPickerContainer = nullptr, *m_roomLobbyContainer = nullptr;
    CCMenuItemSpriteExtra* m_backBtn = nullptr;
    TextInput* m_roomNameInput = nullptr;
    CCLabelBMFont *m_chooseLevelLabel = nullptr, *m_maxPlayersLabel = nullptr, *m_privacyLabel = nullptr, *m_createErrorLabel = nullptr, *m_waitStatusLabel = nullptr;

    int m_levelPage = 0, m_selectedLevelID = 1, m_maxPlayers = 100;
    std::string m_selectedLevelName = "Stereo Madness", m_createdRoomTitle = "";
    bool m_hasChosenLevel = false, m_hasCreatedRoom = false, m_isPublic = true;

    std::vector<MainLevelInfo> m_mainLevels = {
        {1,"Stereo Madness"},{2,"Back On Track"},{3,"Polargeist"},{4,"Dry Out"},{5,"Base After Base"},
        {6,"Cant Let Go"},{7,"Jumper"},{8,"Time Machine"},{9,"Cycles"},{10,"xStep"},{11,"Clutterfunk"},
        {12,"Theory of Everything"},{13,"Electroman Adventures"},{14,"Clubstep"},{15,"Electrodynamix"},
        {16,"Hexagon Force"},{17,"Blast Processing"},{18,"Theory of Everything 2"},
        {19,"Geometrical Dominator"},{20,"Deadlocked"},{21,"Fingerdash"},{22,"Dash"}
    };

    void hideAllViews() {
        for (auto* n : {m_lobbyContainer, m_roomsContainer, m_waitContainer, m_createRoomContainer, m_levelPickerContainer, m_roomLobbyContainer})
            if (n) n->setVisible(false);
    }

    CCMenuItemSpriteExtra* makeBoxBtn(CCSize sz, const char* txt, CCLabelBMFont*& outLbl, SEL_MenuHandler cb, CCPoint pos) {
        auto bg = CCScale9Sprite::create("square02b_001.png"); bg->setColor({130, 65, 20}); bg->setContentSize(sz);
        outLbl = CCLabelBMFont::create(txt, "goldFont.fnt"); outLbl->setScale(0.65f); outLbl->setPosition(sz / 2); bg->addChild(outLbl);
        auto btn = CCMenuItemSpriteExtra::create(bg, this, cb); btn->setPosition(pos); return btn;
    }

    void buildCreateRoomView(CCSize s) {
        m_createRoomContainer = CCNode::create(); m_createRoomContainer->setVisible(false); this->addChild(m_createRoomContainer, 4);
        m_createRoomContainer->addChild(createCleanStripedBG(s), -1);
        auto panel = CCScale9Sprite::create("GJ_square01.png"); panel->setContentSize({380.f, 250.f}); panel->setPosition(s / 2); m_createRoomContainer->addChild(panel);
        m_roomNameInput = TextInput::create(320.f, "ENTER YOUR ROOM NAME", "goldFont.fnt");
        m_roomNameInput->setPosition({s.width / 2, s.height / 2 + 80.f}); m_roomNameInput->setMaxCharCount(24); m_createRoomContainer->addChild(m_roomNameInput);

        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_createRoomContainer->addChild(menu);
        menu->addChild(makeBoxBtn({280.f, 36.f}, "CHOOSE LEVEL", m_chooseLevelLabel, menu_selector(VersusLayer::onOpenLevelPicker), {s.width / 2, s.height / 2 + 25.f}));
        menu->addChild(makeBoxBtn({110.f, 34.f}, "100", m_maxPlayersLabel, menu_selector(VersusLayer::onToggleMaxPlayers), {s.width / 2 - 80.f, s.height / 2 - 25.f}));
        menu->addChild(makeBoxBtn({130.f, 34.f}, "PUBLIC", m_privacyLabel, menu_selector(VersusLayer::onTogglePrivacy), {s.width / 2 + 75.f, s.height / 2 - 25.f}));

        auto createBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("CREATE", 130, true, "bigFont.fnt", "GJ_button_01.png", 32.f, 0.7f), this, menu_selector(VersusLayer::onConfirmCreate));
        createBtn->setPosition({s.width / 2, s.height / 2 - 78.f}); menu->addChild(createBtn);

        m_createErrorLabel = CCLabelBMFont::create("", "bigFont.fnt"); m_createErrorLabel->setColor({255, 80, 80});
        m_createErrorLabel->setScale(0.38f); m_createErrorLabel->setPosition({s.width / 2, s.height / 2 - 108.f});
        m_createErrorLabel->setVisible(false); m_createRoomContainer->addChild(m_createErrorLabel);
    }

    void rebuildLevelPickerPage() {
        auto s = CCDirector::sharedDirector()->getWinSize();
        m_levelPickerContainer->removeAllChildrenWithCleanup(true);
        m_levelPickerContainer->addChild(CCLayerColor::create({165, 65, 0, 255}, s.width, s.height), -1);
        auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_levelPickerContainer->addChild(menu);
        for (int i = 0; i < 4; i++) {
            int idx = m_levelPage * 4 + i;
            if (idx >= (int)m_mainLevels.size()) break;
            auto lbl = CCLabelBMFont::create(m_mainLevels[idx].name.c_str(), "bigFont.fnt"); lbl->setScale(0.75f);
            auto btn = CCMenuItemSpriteExtra::create(lbl, this, menu_selector(VersusLayer::onSelectLevel));
            btn->setTag(m_mainLevels[idx].id); btn->setAnchorPoint({0.f, 0.5f}); btn->setPosition({45.f, s.height - 55.f - (i * 58.f)}); menu->addChild(btn);
        }
        if (m_levelPage == 5) {
            auto soon = CCLabelBMFont::create("Coming soon...", "bigFont.fnt"); soon->setScale(0.8f); soon->setPosition({s.width / 2, 65.f}); m_levelPickerContainer->addChild(soon);
        }
auto down = CCSprite::createWithSpriteFrameName("edit_downBtn_001.png"); down->setColor({120, 45, 0}); down->setScale(1.6f);
auto nextBtn = CCMenuItemSpriteExtra::create(down, this, menu_selector(VersusLayer::onNextLevelPage));
nextBtn->setPosition({s.width / 2, 28.f}); menu->addChild(nextBtn);
}
void rebuildActiveRoomLobby() {
auto s = CCDirector::sharedDirector()->getWinSize();
m_roomLobbyContainer->removeAllChildrenWithCleanup(true);
m_roomLobbyContainer->addChild(createCleanStripedBG(s), -1);
auto title = CCLabelBMFont::create("MULTIPLAYER", "bigFont.fnt"); title->setScale(0.8f); title->setPosition({s.width / 2, s.height - 25.f}); m_roomLobbyContainer->addChild(title);
auto panel = CCScale9Sprite::create("GJ_square01.png"); panel->setContentSize({350.f, 220.f}); panel->setPosition({s.width * 0.46f, s.height * 0.48f}); m_roomLobbyContainer->addChild(panel);
auto gm = GameManager::sharedState();
std::string pName = gm->m_playerName.empty() ? "Player" : gm->m_playerName;
auto card = CCScale9Sprite::create("square02b_001.png"); card->setColor({185, 75, 0}); card->setContentSize({210.f, 44.f});
card->setPosition({panel->getPositionX() - 60.f, panel->getPositionY() + 75.f}); m_roomLobbyContainer->addChild(card);
auto icon = SimplePlayer::create(gm->getPlayerFrame()); icon->setColor(gm->colorForIdx(gm->getPlayerColor())); icon->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
icon->setPosition({24.f, 22.f}); icon->setScale(0.85f); card->addChild(icon);
auto nameLbl = CCLabelBMFont::create(pName.c_str(), "bigFont.fnt"); nameLbl->setAnchorPoint({0.f, 0.5f}); nameLbl->setScale(0.55f); nameLbl->setPosition({52.f, 22.f}); card->addChild(nameLbl);
auto menu = CCMenu::create(); menu->setPosition({0, 0}); m_roomLobbyContainer->addChild(menu);
auto startSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); startSpr->setScale(0.45f);
auto startBtn = CCMenuItemSpriteExtra::create(startSpr, this, menu_selector(VersusLayer::onStartMatch)); startBtn->setPosition({s.width - 30.f, s.height * 0.56f}); menu->addChild(startBtn);
auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"); gearSpr->setScale(0.65f);
auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(VersusLayer::onRoomSettings)); gearBtn->setPosition({s.width - 30.f, s.height * 0.38f}); menu->addChild(gearBtn);
auto cancelBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Cancel Room", 110, true, "bigFont.fnt", "GJ_button_06.png", 28.f, 0.55f), this, menu_selector(VersusLayer::onCancelRoom));
cancelBtn->setPosition({s.width * 0.46f, s.height * 0.16f}); menu->addChild(cancelBtn);
}
void startCountdownAndLaunch() {
hideAllViews();
if (m_backBtn) m_backBtn->setVisible(false);
m_waitContainer->setVisible(true);
m_waitContainer->stopAllActions();
m_waitStatusLabel->setScale(0.65f);
m_waitStatusLabel->setString("WAITING FOR OTHER PLAYER...");
m_waitContainer->runAction(CCSequence::create(
CCDelayTime::create(1.5f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::stepCountdownJoined)),
CCDelayTime::create(1.0f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::stepCountdown3)),
CCDelayTime::create(1.0f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::stepCountdown2)),
CCDelayTime::create(1.0f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::stepCountdown1)),
CCDelayTime::create(1.0f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::stepCountdownGo)),
CCDelayTime::create(0.7f),
CCCallFunc::create(this, callfunc_selector(VersusLayer::launchMultiplayerLevel)),
nullptr
));
}
void stepCountdownJoined() { m_waitStatusLabel->setString("PLAYER JOINED!"); }
void stepCountdown3() { m_waitStatusLabel->setScale(1.3f); m_waitStatusLabel->setString("3..."); }
void stepCountdown2() { m_waitStatusLabel->setString("2..."); }
void stepCountdown1() { m_waitStatusLabel->setString("1..."); }
void stepCountdownGo() { m_waitStatusLabel->setScale(1.5f); m_waitStatusLabel->setString("GO!"); }
void launchMultiplayerLevel() {
g_isMultiplayerMatch = true;
auto lvl = GameLevelManager::sharedState()->getMainLevel(m_selectedLevelID, false);
CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.4f, PlayLayer::scene(lvl, false)));
}
bool init() override {
if (!CCLayer::init()) return false;
auto s = CCDirector::sharedDirector()->getWinSize();
auto bMenu = CCMenu::create(); bMenu->setPosition({0, 0});
m_backBtn = CCMenuItemSpriteExtra::create(CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), this, menu_selector(VersusLayer::onBack));
m_backBtn->setPosition({25.f, s.height - 25.f}); bMenu->addChild(m_backBtn); this->addChild(bMenu, 30);
m_lobbyContainer = CCNode::create(); this->addChild(m_lobbyContainer, 1);
if (auto bg = CCSprite::create(resolveModResource("MultiplayerBG.png").c_str())) {
bg->setPosition(s / 2); bg->setScaleX(s.width / bg->getContentWidth()); bg->setScaleY(s.height / bg->getContentHeight()); m_lobbyContainer->addChild(bg, -1);
}
auto lMenu = CCMenu::create(); lMenu->setPosition({0, 0}); m_lobbyContainer->addChild(lMenu);
if (auto pSpr = CCSprite::create(resolveModResource("Playbutton.png").c_str())) {
pSpr->setScale(1.6f); auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(VersusLayer::onPlay));
pBtn->setPosition({s.width * 0.28f, s.height * 0.65f}); lMenu->addChild(pBtn);
}
if (auto cSpr = CCSprite::create(resolveModResource("Createbutton.png").c_str())) {
cSpr->setScale(1.6f); auto cBtn = CCMenuItemSpriteExtra::create(cSpr, this, menu_selector(VersusLayer::onCreate));
cBtn->setPosition({s.width * 0.28f, s.height * 0.28f}); lMenu->addChild(cBtn);
}
m_waitContainer = CCNode::create(); m_waitContainer->setVisible(false); this->addChild(m_waitContainer, 3);
m_waitContainer->addChild(createCleanStripedBG(s), -1);
m_waitStatusLabel = CCLabelBMFont::create("WAITING FOR OTHER PLAYER...", "bigFont.fnt");
m_waitStatusLabel->setAlignment(kCCTextAlignmentCenter); m_waitStatusLabel->setScale(0.65f); m_waitStatusLabel->setPosition(s / 2);
m_waitContainer->addChild(m_waitStatusLabel);
this->buildCreateRoomView(s);
m_levelPickerContainer = CCNode::create(); m_levelPickerContainer->setVisible(false); this->addChild(m_levelPickerContainer, 5);
m_roomLobbyContainer = CCNode::create(); m_roomLobbyContainer->setVisible(false); this->addChild(m_roomLobbyContainer, 6);
this->setKeypadEnabled(true); return true;
}
void onPlay(CCObject*) { startCountdownAndLaunch(); }
void onCreate(CCObject*) { m_createErrorLabel->setVisible(false); hideAllViews(); m_createRoomContainer->setVisible(true); }
void onOpenLevelPicker(CCObject*) { m_createErrorLabel->setVisible(false); hideAllViews(); m_levelPage = 0; rebuildLevelPickerPage(); m_levelPickerContainer->setVisible(true); }
void onNextLevelPage(CCObject*) { m_levelPage = (m_levelPage + 1) % 6; rebuildLevelPickerPage(); }
void onSelectLevel(CCObject* sender) {
m_selectedLevelID = sender->getTag(); m_hasChosenLevel = true;
for (auto& lvl : m_mainLevels) if (lvl.id == m_selectedLevelID) { m_selectedLevelName = lvl.name; break; }
m_chooseLevelLabel->setString(m_selectedLevelName.c_str()); hideAllViews(); m_createRoomContainer->setVisible(true);
}
void onToggleMaxPlayers(CCObject*) { m_maxPlayers = (m_maxPlayers == 100) ? 50 : (m_maxPlayers == 50) ? 10 : (m_maxPlayers == 10) ? 2 : 100; m_maxPlayersLabel->setString(fmt::format("{}", m_maxPlayers).c_str()); }
void onTogglePrivacy(CCObject*) { m_isPublic = !m_isPublic; m_privacyLabel->setString(m_isPublic ? "PUBLIC" : "PRIVATE"); }
void onConfirmCreate(CCObject*) {
std::string enteredName = m_roomNameInput ? m_roomNameInput->getString() : "";
if (enteredName.empty() || !m_hasChosenLevel) {
m_createErrorLabel->setString(enteredName.empty() && !m_hasChosenLevel ? "Error: Enter a room name and choose a level." : enteredName.empty() ? "Error: Enter a room name." : "Error: Choose a level.");
m_createErrorLabel->setVisible(true); return;
}
m_createErrorLabel->setVisible(false); m_hasCreatedRoom = true; m_createdRoomTitle = enteredName;
if (m_backBtn) m_backBtn->setVisible(false);
hideAllViews(); rebuildActiveRoomLobby(); m_roomLobbyContainer->setVisible(true);
}
void onCancelRoom(CCObject*) {
m_hasCreatedRoom = false; m_hasChosenLevel = false; m_createdRoomTitle = "";
if (m_roomNameInput) m_roomNameInput->setString("");
if (m_chooseLevelLabel) m_chooseLevelLabel->setString("CHOOSE LEVEL");
if (m_backBtn) m_backBtn->setVisible(true);
hideAllViews(); m_lobbyContainer->setVisible(true);
}
void onStartMatch(CCObject*) { startCountdownAndLaunch(); }
void onRoomSettings(CCObject*) { if (m_backBtn) m_backBtn->setVisible(true); hideAllViews(); m_createRoomContainer->setVisible(true); }
void onBack(CCObject*) {
if ((m_roomLobbyContainer && m_roomLobbyContainer->isVisible()) || (m_waitContainer && m_waitContainer->isVisible())) return;
if (m_levelPickerContainer->isVisible()) { hideAllViews(); m_createRoomContainer->setVisible(true); }
else if (!m_lobbyContainer->isVisible()) { hideAllViews(); m_lobbyContainer->setVisible(true); }
else { g_isMultiplayerMatch = false; GameManager::sharedState()->fadeInMenuMusic(); CCDirector::sharedDirector()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade); }
}
void keyBackClicked() override { onBack(nullptr); }
public:
static VersusLayer* create() { auto r = new VersusLayer(); if (r && r->init()) { r->autorelease(); return r; } delete r; return nullptr; }
};
class $modify(MyMenuLayer, MenuLayer) {
bool init() override {
if (!MenuLayer::init()) return false;
g_isMultiplayerMatch = false;
auto btnSpr = CCSprite::create(resolveModResource("MainMenuButton.png").c_str());
if (!btnSpr || btnSpr->getContentSize().width <= 2.f) { btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png"); btnSpr->setScale(0.45f); }
else btnSpr->setScale(48.f / std::max(btnSpr->getContentWidth(), btnSpr->getContentHeight()));
auto mpBtn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(MyMenuLayer::onMultiplayerBtn));
mpBtn->setID("multiplayer-button"_spr);
if (auto bm = this->getChildByID("bottom-menu")) { bm->addChild(mpBtn); bm->updateLayout(); }
return true;
}
void onMultiplayerBtn(CCObject*) {
FMODAudioEngine::sharedEngine()->playMusic(resolveModResource("MultiplayerMusic.mp3").c_str(), true, 0.5f, 0);
auto scene = CCScene::create(); scene->addChild(VersusLayer::create());
CCDirector::sharedDirector()->pushScene(CCTransitionFade::create(0.5f, scene));
}
};
