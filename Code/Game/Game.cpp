#include "Game/Game.hpp"

#include <algorithm>
#include <cstdio>
#include <random>

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Rendering/WorldGrid.hpp"
#include "Game/Simulation/WorldFingerprint.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

#if !defined(RELAY_URL)
#define RELAY_URL ""
#endif

Game* g_theGame = nullptr;

//-----------------------------------------------------------------------------------------
Game::Game(const GameOptions& options)
    : m_options(options)
    , m_isSkillsScreenOpen(options.m_isSkillsScreenOpen)
{
}

//-----------------------------------------------------------------------------------------
bool Game::Start()
{
    if (m_options.m_autoPilotWeapon)
    {
        m_autoPilot = std::make_unique<AutoPilot>();
        if (m_options.m_isHostingOnline || !m_options.m_onlineJoinCode.IsEmpty())
        {
            StartOnline(OnlineRequest{m_options.m_isHostingOnline, m_options.m_onlineJoinCode});
            return true;
        }
        StartRun(RunChoice{m_options.m_autoPilotMode, m_options.m_autoPilotStyle, *m_options.m_autoPilotWeapon,
                           m_options.m_autoPilotTeammate});
    }
    return true;
}

//-----------------------------------------------------------------------------------------
void Game::Shutdown()
{
    m_run.reset();
    m_autoPilot.reset();
    m_teammatePilot.reset();
    m_online.reset();
}

//-----------------------------------------------------------------------------------------
void Game::Update(float deltaSeconds)
{
    HandleGlobalKeys();
    if (m_online) UpdateOnline();
    if (IsRunAdvancing())
    {
        TickRun(deltaSeconds);
        m_announcements.Update(deltaSeconds);
    }
}

//-----------------------------------------------------------------------------------------
void Game::Render() const
{
    if (!m_run) return;

    m_camera.BeginWorldDrawing();
    WorldGrid::Draw(m_camera.GetVisibleWorldBounds());
    m_run->Render(m_camera.GetVisibleWorldBounds());
    if (m_screen == GameScreen::Playing)
    {
        const Party& party = m_run->GetParty();
        for (int seat = 0; seat < party.GetSize(); ++seat)
        {
            if (party.GetMember(seat).IsStanding()) m_cooldownBars.Draw(party.GetPlayer(seat));
        }
        m_partyMarkers.Draw(party);
    }
    m_camera.EndWorldDrawing();
}

//-----------------------------------------------------------------------------------------
void Game::UpdateInterface()
{
    if (m_isOptionsMenuOpen)
    {
        if (m_run && (m_screen == GameScreen::Playing || m_screen == GameScreen::RunOver))
        {
            m_hud.Draw(*m_run, m_localSeat);
        }
        if (const std::optional<OptionsChoice> choice =
                m_optionsMenu.Show(m_screen == GameScreen::Playing, m_playData))
        {
            ApplyOptionsChoice(*choice);
        }
        return;
    }

    switch (m_screen)
    {
    case GameScreen::ChoosingWeapon:
        if (const std::optional<RunChoice> choice = m_startScreen.Show())
        {
            StartRun(*choice);
        }
        else if (const std::optional<OnlineRequest> request = m_startScreen.TakeOnlineRequest())
        {
            StartOnline(*request);
        }
        break;

    case GameScreen::Lobby:
        m_lobbyScreen.Show(*m_online);
        break;

    case GameScreen::Playing:
        m_hud.Draw(*m_run, m_localSeat);
        m_announcements.Draw();
        if (m_online) DrawOnlineStatus();
        if (m_isSkillsScreenOpen)
        {
            if (const std::optional<LoadoutChange> change = m_skillsScreen.Show(m_run->GetPlayer(m_localSeat)))
            {
                ApplyLoadoutChange(*change);
            }
        }
        else if (m_isPaused)
        {
            const char* text = "Paused";
            const Vec2 size = BitmapFont::GetTextDimensions(text, 4.f);
            g_theRenderer->DrawText(((g_theWindow->GetDimensions() - size) * 0.5f).GetRounded(),
                                    text, Rgba8::WHITE, 4.f);
        }
        break;

    case GameScreen::RunOver:
        m_hud.Draw(*m_run, m_localSeat);
        if (m_runOverScreen.Show(*m_run, m_localSeat))
        {
            m_run.reset();
            m_online.reset();
            m_localSeat = 0;
            m_screen = GameScreen::ChoosingWeapon;
        }
        break;
    }
}

//-----------------------------------------------------------------------------------------
String Game::DescribeRunAsReport() const
{
    if (!m_run) return "{}";
    const RunOutcome outcome = !m_run->IsOver() ? RunOutcome::LeftRun : (m_run->WasWon() ? RunOutcome::Won : RunOutcome::Died);
    return PlayReport::Build(*m_run, outcome, m_localSeat);
}

//-----------------------------------------------------------------------------------------
String Game::DescribeRun() const
{
    if (!m_run) return "no run";

    const Player& player = m_run->GetPlayer(m_localSeat);
    String learned;
    for (SkillId skill : player.GetSkills().GetLearnedSkills())
    {
        learned.AppendFormat("%s%s Lv %d", learned.IsEmpty() ? "" : ", ",
                             SkillDefinition::Get(skill).m_name, player.GetSkills().GetLevel(skill));
    }
    const String weapon = String::Format("%s Lv %d", player.GetWeapon().GetName(),
                                          player.GetMastery().GetLevel(player.GetWeapon().GetKind()));

    return String::Format("%s %s at %.1fs (%s), %d kills, %.0f HP | weapon: %s | learned: %s",
                          GameModeInfo::Get(m_run->GetGameMode()).m_name,
                          m_run->IsOver() ? (m_run->WasWon() ? "won" : "died") : "running",
                          m_run->GetElapsedSeconds(),
                          m_run->GetMode().DescribeStatus(m_run->GetParty(), m_run->GetElapsedSeconds()).c_str(),
                          m_run->GetKillCount(), player.GetHealth(), weapon.c_str(),
                          learned.IsEmpty() ? "nothing" : learned.c_str());
}

//-----------------------------------------------------------------------------------------
void Game::StartRun(const RunChoice& choice)
{
    const unsigned int seed = m_autoPilot ? 1u : std::random_device{}();
    m_run = std::make_unique<Run>(choice.m_mode, MakePartySetups(choice), seed);
    m_teammate = choice.m_teammate;
    m_teammatePilot = m_teammate == Teammate::Bot ? std::make_unique<AutoPilot>(1) : nullptr;
    if (m_options.m_learnsEverything)
    {
        for (int seat = 0; seat < m_run->GetParty().GetSize(); ++seat)
        {
            m_run->GetPlayer(seat).LearnEverything();
        }
    }
    if (m_options.m_startingUpgrade)
    {
        for (int seat = 0; seat < m_run->GetParty().GetSize(); ++seat)
        {
            Player& player = m_run->GetPlayer(seat);
            if (player.GetWeapon().CanTake(*m_options.m_startingUpgrade)) player.TakeUpgrade(*m_options.m_startingUpgrade);
        }
    }
    m_announcements.Clear();
    m_isPaused = false;
    m_screen = GameScreen::Playing;
    m_camera.Follow(m_run->GetParty().GetCenter());
}

//-----------------------------------------------------------------------------------------
void Game::FollowWithCamera()
{
    // Online, each screen is its own player's; on a shared screen it is the party's.
    if (m_online || m_run->GetParty().GetSize() == 1)
    {
        m_camera.Follow(m_run->GetPlayer(m_localSeat).GetPosition());
        return;
    }
    m_camera.KeepInFollowBox(m_run->GetParty().GetAllPositions());
}

//-----------------------------------------------------------------------------------------
std::vector<PlayerSetup> Game::MakePartySetups(const RunChoice& choice)
{
    std::vector<PlayerSetup> setups{PlayerSetup{choice.m_weapon, choice.m_style}};
    if (choice.m_teammate != Teammate::None)
    {
        const WeaponKind next = static_cast<WeaponKind>((static_cast<int>(choice.m_weapon) + 1) % WEAPON_KIND_COUNT);
        setups.push_back(PlayerSetup{next, choice.m_style});
    }
    return setups;
}

//-----------------------------------------------------------------------------------------
void Game::HandleGlobalKeys()
{
    if (g_theInput->WasKeyJustPressed(KeyCode::Escape)) HandleEscape();
    if (m_screen != GameScreen::Playing || m_isOptionsMenuOpen) return;

    // Online, the others keep playing, so there is no pause.
    if (g_theInput->WasKeyJustPressed(KeyCode::P) && !m_online) m_isPaused = !m_isPaused;
    if (g_theInput->WasKeyJustPressed(KeyCode::Tab))
    {
        m_isSkillsScreenOpen = !m_isSkillsScreenOpen;
    }
}

//-----------------------------------------------------------------------------------------
void Game::HandleEscape()
{
    const bool hasClosedCodeEntry = m_screen == GameScreen::ChoosingWeapon && m_startScreen.CloseCodeEntry();
    if (hasClosedCodeEntry) return;

    if (m_isOptionsMenuOpen)
    {
        m_isOptionsMenuOpen = false;
    }
    else if (m_screen == GameScreen::Lobby)
    {
        LeaveOnline(String());
    }
    else if (m_isSkillsScreenOpen && m_screen == GameScreen::Playing)
    {
        m_isSkillsScreenOpen = false;
    }
    else if (m_isPaused && m_screen == GameScreen::Playing)
    {
        m_isPaused = false;
    }
    else
    {
        m_isOptionsMenuOpen = true;
    }
}

//-----------------------------------------------------------------------------------------
void Game::ApplyOptionsChoice(OptionsChoice choice)
{
    m_isOptionsMenuOpen = false;
    switch (choice)
    {
    case OptionsChoice::Resume: break;
    case OptionsChoice::ReturnToTitle:
        if (m_screen == GameScreen::Playing) ReportRun(RunOutcome::LeftRun);
        m_run.reset();
        m_online.reset();
        m_localSeat = 0;
        m_isSkillsScreenOpen = false;
        m_screen = GameScreen::ChoosingWeapon;
        break;
    case OptionsChoice::QuitGame:
        if (m_screen == GameScreen::Playing) ReportRun(RunOutcome::QuitGame);
        g_theEngine->Quit();
        break;
    case OptionsChoice::ToggleSharing: m_playData.SetSharing(!m_playData.IsSharing()); break;
    }
}

//-----------------------------------------------------------------------------------------
void Game::ReportRun(RunOutcome outcome)
{
    if (m_autoPilot || !m_run) return;
    m_playData.Submit(PlayReport::Build(*m_run, outcome, m_localSeat));
}

//-----------------------------------------------------------------------------------------
bool Game::IsRunAdvancing() const
{
    if (m_screen != GameScreen::Playing) return false;
    // Online, the run is shared, so no menu of ours can hold it up.
    if (m_online) return true;
    if (m_isPaused || m_isOptionsMenuOpen) return false;
    return !m_isSkillsScreenOpen || m_autoPilot;
}

//-----------------------------------------------------------------------------------------
void Game::ApplyLoadoutChange(const LoadoutChange& change)
{
    if (m_online)
    {
        m_commandReader.QueueLoadoutChange(change);
        return;
    }
    m_run->ApplyLoadoutChange(0, change);
}

//-----------------------------------------------------------------------------------------
void Game::TickRun(float deltaSeconds)
{
    m_commandReader.ReadFrameInput(m_camera);
    if (m_online)
    {
        TickOnlineRun(deltaSeconds);
    }
    else
    {
        if (m_teammate == Teammate::Controller) m_gamepadReader.ReadFrameInput(m_run->GetPlayer(1));
        const int ticks = m_timestep.ConsumeTicks(deltaSeconds);
        for (int tick = 0; tick < ticks && !m_run->IsOver(); ++tick)
        {
            TakeCommandsForTick(m_tickCommands);
            m_run->Tick(m_tickCommands, FixedTimestep::TICK_SECONDS);
        }
    }

    for (const String& announcement : m_run->TakeAnnouncements())
    {
        m_announcements.Add(announcement);
        if (m_autoPilot)
        {
            std::printf("[CombatLearning] %s  %s\n",
                        Hud::FormatClock(m_run->GetElapsedSeconds()).c_str(), announcement.c_str());
        }
    }
    FollowWithCamera();

    if (m_run->IsOver())
    {
        ReportRun(m_run->WasWon() ? RunOutcome::Won : RunOutcome::Died);
        m_screen = GameScreen::RunOver;
        if (m_autoPilot) g_theEngine->Quit();
    }
}

//-----------------------------------------------------------------------------------------
void Game::TakeCommandsForTick(std::vector<PlayerCommand>& commands)
{
    commands.clear();
    commands.push_back(m_autoPilot ? m_autoPilot->TakeCommandForTick(*m_run, FixedTimestep::TICK_SECONDS)
                                   : m_commandReader.TakeCommandForTick());
    switch (m_teammate)
    {
    case Teammate::None: break;
    case Teammate::Controller: commands.push_back(m_gamepadReader.TakeCommandForTick()); break;
    case Teammate::Bot: commands.push_back(m_teammatePilot->TakeCommandForTick(*m_run, FixedTimestep::TICK_SECONDS)); break;
    case Teammate::Count: break;
    }
}

//-----------------------------------------------------------------------------------------
std::string Game::GetRelayUrl() const
{
    return m_options.m_relayUrl.empty() ? std::string(RELAY_URL) : m_options.m_relayUrl;
}

//-----------------------------------------------------------------------------------------
void Game::StartOnline(const OnlineRequest& request)
{
    const WeaponKind weapon = m_options.m_autoPilotWeapon.value_or(WeaponKind::Greatsword);
    m_online = request.m_isHosting ? OnlineSession::Host(GetRelayUrl(), weapon)
                                   : OnlineSession::Join(GetRelayUrl(), request.m_code, weapon);
    m_startScreen.SetMessage(String());
    m_screen = GameScreen::Lobby;
}

//-----------------------------------------------------------------------------------------
void Game::UpdateOnline()
{
    m_online->Update();
    if (const std::optional<OnlineRunStart> start = m_online->TakeRunStart())
    {
        StartOnlineRun(*start);
    }

    const bool isRunGoing = m_screen == GameScreen::Playing && m_run && !m_run->IsOver();
    if (m_online->GetPhase() == OnlinePhase::Over && (m_screen == GameScreen::Lobby || isRunGoing))
    {
        LeaveOnline(m_online->GetProblem());
        return;
    }

    // A scripted host starts as soon as someone joins.
    if (m_autoPilot && m_online->IsHost() && m_online->GetPhase() == OnlinePhase::Lobby)
    {
        if (m_online->GetLobby().size() >= 2) m_online->StartRun();
    }
    if (m_autoPilot && !m_hasPrintedRoomCode && m_online->GetPhase() == OnlinePhase::Lobby)
    {
        std::printf("[online] room %s\n", m_online->GetCode().c_str());
        std::fflush(stdout);
        m_hasPrintedRoomCode = true;
    }
}

//-----------------------------------------------------------------------------------------
void Game::StartOnlineRun(const OnlineRunStart& start)
{
    m_run = std::make_unique<Run>(start.m_mode, start.m_players, start.m_seed);
    m_localSeat = start.m_localSeat;
    m_teammate = Teammate::None;
    m_teammatePilot.reset();
    if (m_autoPilot) m_autoPilot = std::make_unique<AutoPilot>(m_localSeat);
    m_onlineTicksOwed = 0;
    m_secondsWaitingForOthers = 0.f;
    m_announcements.Clear();
    m_isPaused = false;
    m_isSkillsScreenOpen = false;
    m_screen = GameScreen::Playing;
    m_camera.Follow(m_run->GetPlayer(m_localSeat).GetPosition());
}

//-----------------------------------------------------------------------------------------
void Game::LeaveOnline(String reason)
{
    if (m_screen == GameScreen::Playing) ReportRun(RunOutcome::LeftRun);
    if (m_autoPilot)
    {
        std::printf("[online] ended: %s\n", reason.IsEmpty() ? "left" : reason.c_str());
        std::fflush(stdout);
        g_theEngine->Quit();
    }
    m_online.reset();
    m_run.reset();
    m_localSeat = 0;
    m_isSkillsScreenOpen = false;
    m_screen = GameScreen::ChoosingWeapon;
    m_startScreen.SetMessage(std::move(reason));
}

//-----------------------------------------------------------------------------------------
void Game::TickOnlineRun(float deltaSeconds)
{
    // Ticks owed pile up while waiting for others, then are caught up a few at a time.
    constexpr int MAX_TICKS_OWED = 8;
    m_onlineTicksOwed = std::min(m_onlineTicksOwed + m_timestep.ConsumeTicks(deltaSeconds), MAX_TICKS_OWED);

    while (m_onlineTicksOwed > 0 && !m_run->IsOver() && m_online->IsNextTickReady())
    {
        const int tick = m_online->GetNextTick();
        const PlayerCommand localCommand = m_autoPilot
                                               ? m_autoPilot->TakeCommandForTick(*m_run, FixedTimestep::TICK_SECONDS)
                                               : m_commandReader.TakeCommandForTick();
        m_run->Tick(m_online->AdvanceTick(localCommand), FixedTimestep::TICK_SECONDS);
        if (tick % OnlineSession::TICKS_BETWEEN_FINGERPRINTS == 0)
        {
            const uint64_t fingerprint = WorldFingerprint::Of(*m_run);
            m_online->NoteFingerprint(tick, fingerprint);
            if (m_autoPilot)
            {
                std::printf("[online] tick %d fingerprint %016llx\n", tick,
                            static_cast<unsigned long long>(fingerprint));
            }
        }
        --m_onlineTicksOwed;
    }

    const bool isWaiting = m_onlineTicksOwed > 0 && !m_run->IsOver() && !m_online->IsNextTickReady();
    if (isWaiting) m_online->FlushInputs();
    m_secondsWaitingForOthers = isWaiting ? m_secondsWaitingForOthers + deltaSeconds : 0.f;
}

//-----------------------------------------------------------------------------------------
void Game::DrawOnlineStatus() const
{
    constexpr float SECONDS_BEFORE_WAITING_SHOWS = 0.3f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    g_theRenderer->DrawText(Vec2(20.f, 20.f), String::Format("Online  room %s", m_online->GetCode().c_str()),
                            g_theUI->GetStyle().m_dimTextColor, 1.f);

    if (const std::optional<int> driftTick = m_online->GetDriftTick())
    {
        const String warning =
            String::Format("Out of step with the other players since %s: what you see may differ from theirs",
                           Hud::FormatClock(static_cast<float>(*driftTick) * FixedTimestep::TICK_SECONDS).c_str());
        const Vec2 size = BitmapFont::GetTextDimensions(warning, 1.f);
        g_theRenderer->DrawRect(Rect((screenSize.x - size.x) * 0.5f - 8.f, 52.f, size.x + 16.f, size.y + 8.f),
                                Rgba8(120, 20, 20, 220));
        g_theRenderer->DrawText(Vec2((screenSize.x - size.x) * 0.5f, 56.f).GetRounded(), warning, Rgba8::WHITE, 1.f);
    }
    if (m_secondsWaitingForOthers > SECONDS_BEFORE_WAITING_SHOWS)
    {
        const char* text = "Waiting for the other players...";
        const Vec2 size = BitmapFont::GetTextDimensions(text, 2.f);
        g_theRenderer->DrawText(((screenSize - size) * 0.5f).GetRounded(), text, Rgba8::WHITE, 2.f);
    }
}
