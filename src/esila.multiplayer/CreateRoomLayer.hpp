#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class CreateRoomLayer : public CCLayer {
protected:
    bool init() override;

public:
    static CreateRoomLayer* create();
    static CCScene* scene();
};
