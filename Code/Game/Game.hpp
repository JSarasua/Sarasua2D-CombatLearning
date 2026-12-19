#pragma once

#include <memory>

#include "Engine/Core/String.hpp"
#include "Game/Input/AutoPilot.hpp"
#include "Game/Input/PlayerCommandReader.hpp"
#include "Game/Rendering/GameCamera.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/UI/AnnouncementFeed.hpp"
#include "Game/UI/HabitsPanel.hpp"
#include "Game/UI/Hud.hpp"
#include "Game/UI/RunOverScreen.hpp"
#include "Game/UI/WeaponSelectScreen.hpp"

enum class GameScreen
{
    ChoosingWeapon,
    Playing,
    RunOver,
};

struct GameOptions
{
    // When set, an AutoPilot plays a run with this weapon and the game quits when it ends.
    std::optional<WeaponKind> m_autoPilotWeapon;
    bool m_isHabitsPanelVisible = false;
};

//-----------------------------------------------------------------------------------------
// The game: which screen is up, the run in progress, and the systems that show it.
//-----------------------------------------------------------------------------------------
class Game
{
public:
    explicit Game(const GameOptions& options);

    bool Start();
    void Shutdown();

    void Update(float deltaSeconds);

    // The world. Changes nothing.
    void Render() const;

    // Immediate-mode UI draws and reacts to clicks in the same call, and has to draw on top
    // of the world, so it runs after Render.
    void UpdateInterface();

    String DescribeRun() const;

private:
    void StartRun(WeaponKind startingWeapon);
    void HandleGlobalKeys();
    void TickRun(float deltaSeconds);
    PlayerCommand TakeCommandForTick();

    GameOptions m_options;
    GameScreen m_screen = GameScreen::ChoosingWeapon;
    std::unique_ptr<Run> m_run;
    std::unique_ptr<AutoPilot> m_autoPilot;

    FixedTimestep m_timestep;
    PlayerCommandReader m_commandReader;
    GameCamera m_camera;

    WeaponSelectScreen m_weaponSelectScreen;
    Hud m_hud;
    AnnouncementFeed m_announcements;
    HabitsPanel m_habitsPanel;
    RunOverScreen m_runOverScreen;

    bool m_isPaused = false;
    bool m_isHabitsPanelVisible = false;
};

extern Game* g_theGame;
