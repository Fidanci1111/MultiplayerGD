#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class RoomBrowserLayer : public CCLayer {
protected:
    bool init() override;

public:
    static RoomBrowserLayer* create();
    static CCScene* scene();
};
