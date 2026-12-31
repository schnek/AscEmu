/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "Wintergrasp.hpp"

#include "Logging/Logger.hpp"
#include "Map/Management/MapMgr.hpp"
#include "Map/Maps/WorldMap.hpp"
#include "Server/EventMgr.h"
#include "Server/Script/ScriptMgr.hpp"

Wintergrasp& Wintergrasp::getInstance()
{
    static Wintergrasp instance;
    return instance;
}

void Wintergrasp::initialize()
{
    if (m_initialized)
        return;

    m_initialized = true;
    m_holder = sEventMgr.GetEventHolder(WORLD_INSTANCE);
    sEventMgr.AddEvent(this, &Wintergrasp::update, EVENT_SCRIPT_UPDATE_EVENT, 1000, 0, 0);
}

void Wintergrasp::update()
{
    updatePhase(std::time(nullptr));
    updateWorldStates();
}

void Wintergrasp::updatePhase(time_t now)
{
    const time_t cycleStart = (now / BattleInterval) * BattleInterval;
    const time_t nextBattleStart = cycleStart + BattleInterval;

    Phase nextPhase = Phase::Inactive;
    time_t nextDeadline = nextBattleStart;

    if (now < cycleStart + BattleDuration)
    {
        nextPhase = Phase::InProgress;
        nextDeadline = cycleStart + BattleDuration;
    }
    else if (now >= nextBattleStart - PreparationDuration)
    {
        nextPhase = Phase::Preparing;
    }

    if (nextPhase == m_phase && nextDeadline == m_phaseDeadline)
        return;

    m_phase = nextPhase;
    m_phaseDeadline = nextDeadline;

    switch (m_phase)
    {
        case Phase::Inactive:
            sLogger.info("Wintergrasp: battle inactive; next battle starts at {}.", static_cast<uint32_t>(m_phaseDeadline));
            break;
        case Phase::Preparing:
            sLogger.info("Wintergrasp: preparation started; battle starts at {}.", static_cast<uint32_t>(m_phaseDeadline));
            break;
        case Phase::InProgress:
            sLogger.info("Wintergrasp: battle started; battle ends at {}.", static_cast<uint32_t>(m_phaseDeadline));
            break;
    }
}

void Wintergrasp::updateWorldStates()
{
    WorldMap* worldMap = sMapMgr.findWorldMap(MapId);
    if (worldMap == nullptr)
    {
        m_lastWorldMap = nullptr;
        return;
    }

    const uint32_t showTimer = m_phase == Phase::Inactive ? 0 : 1;
    const uint32_t timer = static_cast<uint32_t>(m_phaseDeadline);
    const bool mapChanged = worldMap != m_lastWorldMap;

    const bool updateShowTimer = mapChanged || showTimer != m_lastShowTimer;
    const bool updateTimer = mapChanged || timer != m_lastTimer;

    if (!updateShowTimer && !updateTimer)
        return;

    worldMap->queueMapTask([worldMap, showTimer, timer, updateShowTimer, updateTimer]()
    {
        auto& worldStates = worldMap->getWorldStatesHandler();

        if (updateShowTimer)
            worldStates.SetWorldStateForZone(ZoneId, 0, WorldStateShowTimer, showTimer);

        if (updateTimer)
        {
            worldStates.SetWorldStateForZone(ZoneId, 0, WorldStateTimer, timer);
            worldStates.SetWorldStateForZone(ZoneId, 0, WorldStateTimerAlternate, timer);
        }
    });

    m_lastWorldMap = worldMap;
    m_lastShowTimer = showTimer;
    m_lastTimer = timer;
}

void SetupWintergrasp(ScriptMgr* /*mgr*/)
{
    Wintergrasp::getInstance().initialize();
}
