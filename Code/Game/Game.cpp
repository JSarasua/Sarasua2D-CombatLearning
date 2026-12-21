#include "Game/Game.hpp"

#include <cstdio>
#include <random>

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Rendering/WorldGrid.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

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
}

//-----------------------------------------------------------------------------------------
void Game::Update(float deltaSeconds)
{
    HandleGlobalKeys();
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
        if (m_run && m_screen != GameScreen::ChoosingWeapon) m_hud.Draw(*m_run);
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
        break;

    case GameScreen::Playing:
        m_hud.Draw(*m_run);
        m_announcements.Draw();
        if (m_isSkillsScreenOpen)
        {
            if (const std::optional<LoadoutChange> change = m_skillsScreen.Show(m_run->GetPlayer()))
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
        m_hud.Draw(*m_run);
        if (m_runOverScreen.Show(*m_run))
        {
            m_run.reset();
            m_screen = GameScreen::ChoosingWeapon;
        }
        break;
    }
}

//-----------------------------------------------------------------------------------------
String Game::DescribeRun() const
{
    if (!m_run) return "no run";

    const Player& player = m_run->GetPlayer();
    String learned;
    for (SkillId skill : player.GetSkills().GetLearnedSkills())
    {
        learned.AppendFormat("%s%s Lv %d", learned.IsEmpty() ? "" : ", ",
                             SkillDefinition::Get(skill).m_name, player.GetSkills().GetLevel(skill));
    }
    String weapons;
    for (WeaponKind weapon : player.GetWeapons().GetWeapons())
    {
        weapons.AppendFormat("%s%s Lv %d", weapons.IsEmpty() ? "" : ", ",
                             WeaponDefinition::Get(weapon).m_name,
                             player.GetMastery().GetLevel(weapon));
    }

    return String::Format("%s %s at %.1fs (%s), %d kills, %.0f HP | weapons: %s | learned: %s",
                          GameModeInfo::Get(m_run->GetGameMode()).m_name,
                          m_run->IsOver() ? (m_run->WasWon() ? "won" : "died") : "running",
                          m_run->GetElapsedSeconds(),
                          m_run->GetMode().DescribeStatus(m_run->GetParty(), m_run->GetElapsedSeconds()).c_str(),
                          m_run->GetKillCount(), player.GetHealth(), weapons.c_str(),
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
    m_announcements.Clear();
    m_isPaused = false;
    m_screen = GameScreen::Playing;
    m_camera.Follow(m_run->GetParty().GetCenter());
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

    if (g_theInput->WasKeyJustPressed(KeyCode::P)) m_isPaused = !m_isPaused;
    if (g_theInput->WasKeyJustPressed(KeyCode::Tab))
    {
        m_isSkillsScreenOpen = !m_isSkillsScreenOpen;
    }
}

//-----------------------------------------------------------------------------------------
void Game::HandleEscape()
{
    if (m_isOptionsMenuOpen)
    {
        m_isOptionsMenuOpen = false;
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
    m_playData.Submit(PlayReport::Build(*m_run, outcome));
}

//-----------------------------------------------------------------------------------------
bool Game::IsRunAdvancing() const
{
    if (m_screen != GameScreen::Playing || m_isPaused || m_isOptionsMenuOpen) return false;
    return !m_isSkillsScreenOpen || m_autoPilot;
}

//-----------------------------------------------------------------------------------------
void Game::ApplyLoadoutChange(const LoadoutChange& change)
{
    Player& player = m_run->GetPlayer();
    if (change.m_skill)
    {
        player.TryEquip(*change.m_skill, change.m_slot);
    }
    else
    {
        player.Unequip(change.m_slot);
    }
    m_run->NoteLoadoutChange();
}

//-----------------------------------------------------------------------------------------
void Game::TickRun(float deltaSeconds)
{
    m_commandReader.ReadFrameInput(m_camera);
    if (m_teammate == Teammate::Controller) m_gamepadReader.ReadFrameInput(m_run->GetPlayer(1));

    const int ticks = m_timestep.ConsumeTicks(deltaSeconds);
    for (int tick = 0; tick < ticks && !m_run->IsOver(); ++tick)
    {
        TakeCommandsForTick(m_tickCommands);
        m_run->Tick(m_tickCommands, FixedTimestep::TICK_SECONDS);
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
    m_camera.Follow(m_run->GetParty().GetCenter());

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
