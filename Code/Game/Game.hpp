#pragma once

#include <memory>

#include "Engine/Core/String.hpp"
#include "Game/Input/AutoPilot.hpp"
#include "Game/Input/GamepadCommandReader.hpp"
#include "Game/Input/PlayerCommandReader.hpp"
#include "Game/Network/OnlineSession.hpp"
#include "Game/PlayData/PlayDataSink.hpp"
#include "Game/PlayData/PlayReport.hpp"
#include "Game/Rendering/GameCamera.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/UI/AnnouncementFeed.hpp"
#include "Game/UI/CooldownBars.hpp"
#include "Game/UI/Hud.hpp"
#include "Game/UI/LobbyScreen.hpp"
#include "Game/UI/OptionsMenu.hpp"
#include "Game/UI/PartyMarkers.hpp"
#include "Game/Weapons/WeaponUpgrade.hpp"
#include "Game/UI/RunOverScreen.hpp"
#include "Game/UI/SkillsScreen.hpp"
#include "Game/UI/StartScreen.hpp"

enum class GameScreen
{
    ChoosingWeapon,
    Lobby,
    Playing,
    RunOver,
};

struct GameOptions
{
    // When set, an AutoPilot plays a run with this weapon and the game quits when it ends.
    std::optional<WeaponKind> m_autoPilotWeapon;
    GameMode m_autoPilotMode = GameMode::Survival;
    CombatStyle m_autoPilotStyle = CombatStyle::LearnByUse;
    Teammate m_autoPilotTeammate = Teammate::None;
    // Opens the skills screen at the start; an autopilot run keeps playing under it.
    bool m_isSkillsScreenOpen = false;
    // Every run starts knowing every skill, for trying abilities out.
    bool m_learnsEverything = false;
    // Every player whose weapon it fits starts the run with this upgrade, for trying it out.
    std::optional<WeaponUpgradeId> m_startingUpgrade;
    // With an autopilot: host a room and start once someone joins, or join this room.
    bool m_isHostingOnline = false;
    String m_onlineJoinCode;
    // The multiplayer relay; empty uses the one this build was made with (RELAY_URL).
    std::string m_relayUrl;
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
    // The play report this run would send, for scripted runs to read.
    String DescribeRunAsReport() const;

private:
    void StartRun(const RunChoice& choice);
    void StartOnline(const OnlineRequest& request);
    void UpdateOnline();
    void StartOnlineRun(const OnlineRunStart& start);
    // Back to the title screen, saying why if there is a reason. By value: the reason often
    // belongs to the session this ends.
    void LeaveOnline(String reason);
    void TickOnlineRun(float deltaSeconds);
    void DrawOnlineStatus() const;
    std::string GetRelayUrl() const;
    void HandleGlobalKeys();
    // Esc closes whatever menu is up; with none up, it opens the options menu.
    void HandleEscape();
    void ApplyOptionsChoice(OptionsChoice choice);
    // Autopilot runs are tests, not play, so they are never reported.
    void ReportRun(RunOutcome outcome);
    void TickRun(float deltaSeconds);
    void FollowWithCamera();
    bool IsRunAdvancing() const;
    void ApplyLoadoutChange(const LoadoutChange& change);
    // One command per seat: the keyboard (or autopilot) for P1, then the teammate.
    void TakeCommandsForTick(std::vector<PlayerCommand>& commands);
    static std::vector<PlayerSetup> MakePartySetups(const RunChoice& choice);

    GameOptions m_options;
    GameScreen m_screen = GameScreen::ChoosingWeapon;
    std::unique_ptr<Run> m_run;
    std::unique_ptr<AutoPilot> m_autoPilot;
    std::unique_ptr<OnlineSession> m_online;
    // Which player in the run is at this keyboard: always 0 unless online.
    int m_localSeat = 0;
    int m_onlineTicksOwed = 0;
    float m_secondsWaitingForOthers = 0.f;
    // A scripted host prints its room code once, for the script to hand to the joiner.
    bool m_hasPrintedRoomCode = false;
    Teammate m_teammate = Teammate::None;
    std::unique_ptr<AutoPilot> m_teammatePilot;
    GamepadCommandReader m_gamepadReader{0};
    std::vector<PlayerCommand> m_tickCommands;

    FixedTimestep m_timestep;
    PlayerCommandReader m_commandReader;
    GameCamera m_camera;

    StartScreen m_startScreen;
    LobbyScreen m_lobbyScreen;
    Hud m_hud;
    CooldownBars m_cooldownBars;
    PartyMarkers m_partyMarkers;
    AnnouncementFeed m_announcements;
    SkillsScreen m_skillsScreen;
    RunOverScreen m_runOverScreen;
    OptionsMenu m_optionsMenu;
    PlayDataSink m_playData;

    bool m_isPaused = false;
    bool m_isSkillsScreenOpen = false;
    bool m_isOptionsMenuOpen = false;
};

extern Game* g_theGame;
