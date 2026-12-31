/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Platform/SymbolVisibility.hpp"

#include <cstdint>
#include <ctime>

class WorldMap;

class SERVER_DECL WintergraspMgr
{
public:
    static WintergraspMgr& getInstance();

    void update(uint32_t diff);

private:
    enum class Phase : uint8_t
    {
        Inactive,
        Preparing,
        InProgress
    };

    static constexpr uint32_t MapId = 571;
    static constexpr uint32_t ZoneId = 4197;
    static constexpr uint32_t UpdateInterval = 1000;

    static constexpr time_t BattleInterval = 3 * 60 * 60;
    static constexpr time_t PreparationDuration = 15 * 60;
    static constexpr time_t BattleDuration = 30 * 60;

    static constexpr uint32_t WorldStateShowTimer = 3710;
    static constexpr uint32_t WorldStateTimer = 3781;
    static constexpr uint32_t WorldStateTimerAlternate = 4354;

    void updatePhase(time_t now);
    void updateWorldStates();

    Phase m_phase = Phase::Inactive;
    time_t m_phaseDeadline = 0;
    uint32_t m_updateTimer = 0;
    WorldMap* m_lastWorldMap = nullptr;
    uint32_t m_lastShowTimer = UINT32_MAX;
    uint32_t m_lastTimer = UINT32_MAX;
    bool m_initialized = false;
};

#define sWintergraspMgr WintergraspMgr::getInstance()
