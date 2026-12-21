#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Game.hpp"
#include "Game/Simulation/DeterminismCheck.hpp"
#include "Game/Simulation/FixedTimestep.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
// The game owns the engine, and the engine owns every system.
//
// The arguments let a build be checked without anyone watching a window:
//
//   CombatLearning --autoplay bow --frames 7200 --shot out.png
//
// plays two minutes of game time with the AutoPilot, one tick per frame, saves the last
// frame, and prints how the run went.
//-----------------------------------------------------------------------------------------
class LaunchOptions
{
public:
    const char* m_screenshotPath = nullptr;
    int m_frameLimit = 0;  // 0 means run until the window is closed
    bool m_isDeterminismCheck = false;
    int m_determinismTraceTicks = 0;
    int m_windowWidth = 1280;
    int m_windowHeight = 720;
    GameOptions m_gameOptions;

    static LaunchOptions Parse(int argc, char** argv);

private:
    static std::optional<WeaponKind> FindWeaponNamed(const char* name);
    static std::optional<WeaponUpgradeId> FindUpgradeNamed(const char* name);
    [[noreturn]] static void ExitWithUsage();
};

//-----------------------------------------------------------------------------------------
LaunchOptions LaunchOptions::Parse(int argc, char** argv)
{
    LaunchOptions options;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc)
        {
            options.m_screenshotPath = argv[++i];
        }
        else if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
        {
            options.m_frameLimit = std::atoi(argv[++i]);
        }
        else if (std::strcmp(argv[i], "--autoplay") == 0 && i + 1 < argc)
        {
            options.m_gameOptions.m_autoPilotWeapon = FindWeaponNamed(argv[++i]);
            if (!options.m_gameOptions.m_autoPilotWeapon) ExitWithUsage();
        }
        else if (std::strcmp(argv[i], "--expedition") == 0)
        {
            options.m_gameOptions.m_autoPilotMode = GameMode::Expedition;
        }
        else if (std::strcmp(argv[i], "--size") == 0 && i + 1 < argc)
        {
            const std::vector<String> size = String(argv[++i]).Split('x');
            if (size.size() != 2) ExitWithUsage();
            options.m_windowWidth = std::atoi(size[0].c_str());
            options.m_windowHeight = std::atoi(size[1].c_str());
        }
        else if (std::strcmp(argv[i], "--skills") == 0)
        {
            options.m_gameOptions.m_isSkillsScreenOpen = true;
        }
        else if (std::strcmp(argv[i], "--host") == 0)
        {
            options.m_gameOptions.m_isHostingOnline = true;
        }
        else if (std::strcmp(argv[i], "--join") == 0 && i + 1 < argc)
        {
            options.m_gameOptions.m_onlineJoinCode = argv[++i];
        }
        else if (std::strcmp(argv[i], "--relay") == 0 && i + 1 < argc)
        {
            options.m_gameOptions.m_relayUrl = argv[++i];
        }
        else if (std::strcmp(argv[i], "--bot-teammate") == 0)
        {
            options.m_gameOptions.m_autoPilotTeammate = Teammate::Bot;
        }
        else if (std::strcmp(argv[i], "--rotation") == 0)
        {
            options.m_gameOptions.m_autoPilotStyle = CombatStyle::Rotation;
        }
        else if (std::strcmp(argv[i], "--determinism-trace") == 0 && i + 1 < argc)
        {
            options.m_determinismTraceTicks = std::atoi(argv[++i]);
        }
        else if (std::strcmp(argv[i], "--determinism") == 0)
        {
            options.m_isDeterminismCheck = true;
        }
        else if (std::strcmp(argv[i], "--upgrade") == 0 && i + 1 < argc)
        {
            options.m_gameOptions.m_startingUpgrade = FindUpgradeNamed(argv[++i]);
            if (!options.m_gameOptions.m_startingUpgrade) ExitWithUsage();
        }
        else if (std::strcmp(argv[i], "--learn-all") == 0)
        {
            options.m_gameOptions.m_learnsEverything = true;
        }
        else
        {
            ExitWithUsage();
        }
    }
    if (options.m_screenshotPath && options.m_frameLimit <= 0) options.m_frameLimit = 2;
    return options;
}

//-----------------------------------------------------------------------------------------
std::optional<WeaponKind> LaunchOptions::FindWeaponNamed(const char* name)
{
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind kind = static_cast<WeaponKind>(index);
        if (String(WeaponDefinition::Get(kind).m_name).Equals(name, true)) return kind;
    }
    return std::nullopt;
}

//-----------------------------------------------------------------------------------------
std::optional<WeaponUpgradeId> LaunchOptions::FindUpgradeNamed(const char* name)
{
    for (int index = 0; index < WEAPON_UPGRADE_COUNT; ++index)
    {
        const WeaponUpgradeId upgrade = static_cast<WeaponUpgradeId>(index);
        if (String(WeaponUpgrade::Get(upgrade).m_name).GetReplaced(" ", "").Equals(name, true)) return upgrade;
    }
    return std::nullopt;
}

//-----------------------------------------------------------------------------------------
void LaunchOptions::ExitWithUsage()
{
    std::fprintf(stderr,
                 "usage: CombatLearning [--autoplay greatsword|shortsword|bow|staff] "
                 "[--expedition] [--rotation] [--bot-teammate] [--host | --join <code>] [--relay <ws url>] [--skills] [--learn-all] [--upgrade <name, e.g. RicochetBow>] [--determinism] [--size <width>x<height>] [--shot <file.png>] [--frames <n>]\n");
    std::exit(2);
}

//-----------------------------------------------------------------------------------------
int main(int argc, char** argv)
{
    const LaunchOptions options = LaunchOptions::Parse(argc, argv);
    if (options.m_determinismTraceTicks > 0)
    {
        DeterminismCheck::PrintTrace(options.m_determinismTraceTicks);
        return 0;
    }
    if (options.m_isDeterminismCheck)
    {
        DeterminismCheck::PrintAll();
        return 0;
    }
    const bool isAutoPiloted = options.m_gameOptions.m_autoPilotWeapon.has_value();

    EngineConfig config;
    config.m_windowConfig.m_title = "Combat Learning";
    config.m_windowConfig.m_width = options.m_windowWidth;
    config.m_windowConfig.m_height = options.m_windowHeight;
    // Vsync off when frames are being counted, so a scripted run finishes in seconds rather
    // than at the monitor's pace.
    config.m_windowConfig.m_isVsyncEnabled = (options.m_frameLimit == 0);
    // A scripted run is checked by its output and screenshot, so it stays out of the way.
    config.m_windowConfig.m_isHidden = (options.m_frameLimit > 0);

    g_theEngine = new Engine(config);
    if (!g_theEngine->Start())
    {
        delete g_theEngine;
        return 1;
    }

    g_theGame = new Game(options.m_gameOptions);
    if (!g_theGame->Start())
    {
        std::fprintf(stderr, "[CombatLearning] the game could not start\n");
        return 1;
    }

    const Rgba8 backgroundColor = Rgba8::FromHex(0x1B1F17FF);
    g_theEngine->RunMainLoop(backgroundColor, [options, isAutoPiloted]
    {
        // An autopiloted run advances exactly one tick per frame, so a frame count is a
        // game-time duration no matter how fast the machine draws.
        const float deltaSeconds =
            isAutoPiloted ? FixedTimestep::TICK_SECONDS : g_theEngine->GetDeltaSeconds();
        g_theGame->Update(deltaSeconds);
        g_theGame->Render();
        g_theGame->UpdateInterface();

        if (options.m_screenshotPath && g_theEngine->GetFrameNumber() == options.m_frameLimit)
        {
            g_theRenderer->RequestScreenshot(options.m_screenshotPath);
        }

        if (options.m_frameLimit > 0 && g_theEngine->GetFrameNumber() >= options.m_frameLimit)
        {
            g_theEngine->Quit();
        }
    });

    if (isAutoPiloted)
    {
        std::printf("[CombatLearning] %s\n", g_theGame->DescribeRun().c_str());
        std::printf("[report] %s\n", g_theGame->DescribeRunAsReport().c_str());
    }

    g_theGame->Shutdown();
    delete g_theGame;
    g_theGame = nullptr;

    g_theEngine->Shutdown();
    delete g_theEngine;
    g_theEngine = nullptr;
    return 0;
}
