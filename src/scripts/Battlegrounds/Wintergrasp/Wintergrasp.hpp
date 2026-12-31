/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Server/EventableObject.h"
#include "Platform/SymbolVisibility.hpp"

#include <cstdint>
#include <ctime>

class WorldMap;

class SERVER_DECL Wintergrasp : public EventableObject
{
public:
    static Wintergrasp& getInstance();

    void Initialize();
    void Update();

private:
    enum class Phase : uint8_t
    {
        Inactive,
        Preparing,
        InProgress
    };

    static constexpr uint32_t WINTERGRASP_MAP_ID = 571;
    static constexpr uint32_t WINTERGRASP_ZONE_ID = 4197;

    static constexpr std::time_t BATTLE_INTERVAL = 3 * 60 * 60;
    static constexpr std::time_t PREPARATION_DURATION = 15 * 60;
    static constexpr std::time_t BATTLE_DURATION = 30 * 60;

    static constexpr uint32_t WORLD_STATE_SHOW_TIMER = 3710;
    static constexpr uint32_t WORLD_STATE_TIMER = 3781;
    static constexpr uint32_t WORLD_STATE_TIMER_ALTERNATE = 4354;

    void UpdatePhase(std::time_t now);
    void UpdateWorldStates();

    Phase m_phase = Phase::Inactive;
    std::time_t m_phaseDeadline = 0;
    WorldMap* m_lastWorldMap = nullptr;
    uint32_t m_lastShowTimer = UINT32_MAX;
    uint32_t m_lastTimer = UINT32_MAX;
    bool m_initialized = false;
};
