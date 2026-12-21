cmake_minimum_required(VERSION 3.24)
project(CombatLearning VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# The engine lives in its own repository, checked out beside this one.
set(ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Sarasua2D-Engine" CACHE PATH
        "Path to the Engine2D repository")

if (NOT EXISTS "${ENGINE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
            "Engine2D not found at '${ENGINE_DIR}'.\n"
            "Clone it beside this repository, or configure with -DENGINE_DIR=<path>.")
endif ()

add_subdirectory("${ENGINE_DIR}" engine-build)

# Everything but main() goes in a library, so the tests link the same game code the
# executable does.
set(GAME_SOURCES
        Code/Game/Abilities/AbilityLoadout.cpp
        Code/Game/Abilities/AbilityLoadout.hpp
        Code/Game/Abilities/LoadoutChange.hpp
        Code/Game/Abilities/AbilitySlot.hpp
        Code/Game/Abilities/FollowUpWindow.cpp
        Code/Game/Abilities/FollowUpWindow.hpp
        Code/Game/Abilities/SlottedAbilityController.cpp
        Code/Game/Abilities/SlottedAbilityController.hpp
        Code/Game/Abilities/WeaponLoadouts.cpp
        Code/Game/Abilities/WeaponLoadouts.hpp
        Code/Game/Combat/AttackModifiers.cpp
        Code/Game/Combat/AttackSource.hpp
        Code/Game/Combat/AttackModifiers.hpp
        Code/Game/Combat/CombatSystem.cpp
        Code/Game/Combat/CombatSystem.hpp
        Code/Game/Combat/DelayedBlast.cpp
        Code/Game/Combat/DelayedBlast.hpp
        Code/Game/Combat/DamageCredit.hpp
        Code/Game/Combat/DamageLedger.cpp
        Code/Game/Combat/DamageLedger.hpp
        Code/Game/Combat/HitTally.cpp
        Code/Game/Combat/HitTally.hpp
        Code/Game/Combat/ImpactEffects.cpp
        Code/Game/Combat/ImpactEffects.hpp
        Code/Game/Combat/MeleeSwing.cpp
        Code/Game/Combat/MeleeSwing.hpp
        Code/Game/Combat/Projectile.cpp
        Code/Game/Combat/Projectile.hpp
        Code/Game/Combat/SpinAttack.cpp
        Code/Game/Combat/SpinAttack.hpp
        Code/Game/Combat/TravellingWave.cpp
        Code/Game/Combat/TravellingWave.hpp
        Code/Game/Combat/WardRing.cpp
        Code/Game/Combat/WardRing.hpp
        Code/Game/Game.cpp
        Code/Game/Game.hpp
        Code/Game/Input/GamepadCommandReader.cpp
        Code/Game/Input/GamepadCommandReader.hpp
        Code/Game/Input/AutoPilot.cpp
        Code/Game/Input/AutoPilot.hpp
        Code/Game/Input/ButtonState.hpp
        Code/Game/Input/PlayerCommand.hpp
        Code/Game/Input/PlayerCommandReader.cpp
        Code/Game/Input/PlayerCommandReader.hpp
        Code/Game/Learning/ActionKind.hpp
        Code/Game/Learning/ActionRecorder.cpp
        Code/Game/Learning/ActionRecorder.hpp
        Code/Game/Learning/SkillBook.cpp
        Code/Game/Learning/SkillBook.hpp
        Code/Game/Learning/SkillDefinition.cpp
        Code/Game/Learning/SkillDefinition.hpp
        Code/Game/Learning/SkillLearning.cpp
        Code/Game/Learning/SkillLearning.hpp
        Code/Game/Learning/SkillLevel.cpp
        Code/Game/Learning/SkillLevel.hpp
        Code/Game/Learning/WeaponMastery.cpp
        Code/Game/Learning/WeaponMastery.hpp
        Code/Game/Mobs/DamageDealt.hpp
        Code/Game/Mobs/Mob.cpp
        Code/Game/Mobs/Mob.hpp
        Code/Game/Mobs/MobDefinition.cpp
        Code/Game/Mobs/MobDefinition.hpp
        Code/Game/Mobs/MobSwarm.cpp
        Code/Game/Mobs/MobSwarm.hpp
        Code/Game/Mobs/WaveDirector.cpp
        Code/Game/Mobs/WaveDirector.hpp
        Code/Game/PlayData/JsonWriter.cpp
        Code/Game/PlayData/JsonWriter.hpp
        Code/Game/PlayData/PlayDataSink.cpp
        Code/Game/PlayData/PlayDataSink.hpp
        Code/Game/PlayData/PlayReport.cpp
        Code/Game/PlayData/PlayReport.hpp
        Code/Game/Player/ArcaneShield.cpp
        Code/Game/Player/ArcaneShield.hpp
        Code/Game/Player/Player.cpp
        Code/Game/Player/Player.hpp
        Code/Game/Player/PrimaryAttackController.cpp
        Code/Game/Player/PrimaryAttackController.hpp
        Code/Game/Player/RotationResources.cpp
        Code/Game/Player/RotationResources.hpp
        Code/Game/Rendering/GameCamera.cpp
        Code/Game/Rendering/GameCamera.hpp
        Code/Game/Rendering/WorldGrid.cpp
        Code/Game/Rendering/WorldGrid.hpp
        Code/Game/Run/CombatStyle.cpp
        Code/Game/Run/CombatStyle.hpp
        Code/Game/Network/CommandCodec.cpp
        Code/Game/Network/CommandCodec.hpp
        Code/Game/Network/LockstepInputs.cpp
        Code/Game/Network/LockstepInputs.hpp
        Code/Game/Network/OnlineSession.cpp
        Code/Game/Network/OnlineSession.hpp
        Code/Game/Run/Challenge.cpp
        Code/Game/Run/Challenge.hpp
        Code/Game/Run/Party.cpp
        Code/Game/Run/Party.hpp
        Code/Game/Run/Run.cpp
        Code/Game/Run/Run.hpp
        Code/Game/Run/RunStats.cpp
        Code/Game/Run/RunStats.hpp
        Code/Game/Run/ExpeditionMap.cpp
        Code/Game/Run/ExpeditionMap.hpp
        Code/Game/Run/ExpeditionMode.cpp
        Code/Game/Run/ExpeditionMode.hpp
        Code/Game/Run/GameMode.cpp
        Code/Game/Run/GameMode.hpp
        Code/Game/Run/RunMode.cpp
        Code/Game/Run/RunMode.hpp
        Code/Game/Run/SurvivalMode.cpp
        Code/Game/Run/SurvivalMode.hpp
        Code/Game/Run/SwarmEvent.cpp
        Code/Game/Run/SwarmEvent.hpp
        Code/Game/World/GroundDecor.cpp
        Code/Game/World/GroundDecor.hpp
        Code/Game/World/NavigationField.cpp
        Code/Game/World/NavigationField.hpp
        Code/Game/World/Obstacle.cpp
        Code/Game/World/Obstacle.hpp
        Code/Game/World/WorldInteractions.cpp
        Code/Game/World/WorldInteractions.hpp
        Code/Game/World/WorldMap.cpp
        Code/Game/World/WorldMap.hpp
        Code/Game/Simulation/DeterminismCheck.cpp
        Code/Game/Simulation/DeterminismCheck.hpp
        Code/Game/Simulation/FixedTimestep.cpp
        Code/Game/Simulation/FixedTimestep.hpp
        Code/Game/Simulation/WorldFingerprint.cpp
        Code/Game/Simulation/WorldFingerprint.hpp
        Code/Game/UI/AbilitySlotStyle.cpp
        Code/Game/UI/AbilitySlotStyle.hpp
        Code/Game/UI/AnnouncementFeed.cpp
        Code/Game/UI/AnnouncementFeed.hpp
        Code/Game/UI/CooldownBars.cpp
        Code/Game/UI/CooldownBars.hpp
        Code/Game/UI/Hud.cpp
        Code/Game/UI/Hud.hpp
        Code/Game/UI/LobbyScreen.cpp
        Code/Game/UI/LobbyScreen.hpp
        Code/Game/UI/MomentumStyle.cpp
        Code/Game/UI/MomentumStyle.hpp
        Code/Game/UI/PartyMarkers.cpp
        Code/Game/UI/PartyMarkers.hpp
        Code/Game/UI/OptionsMenu.cpp
        Code/Game/UI/OptionsMenu.hpp
        Code/Game/UI/RunOverScreen.cpp
        Code/Game/UI/RunOverScreen.hpp
        Code/Game/UI/InteractionMarker.cpp
        Code/Game/UI/InteractionMarker.hpp
        Code/Game/UI/SkillsScreen.cpp
        Code/Game/UI/SkillsScreen.hpp
        Code/Game/UI/StartScreen.cpp
        Code/Game/UI/StartScreen.hpp
        Code/Game/Weapons/WeaponDefinition.cpp
        Code/Game/Weapons/WeaponDefinition.hpp
        Code/Game/Weapons/HeldWeapon.cpp
        Code/Game/Weapons/HeldWeapon.hpp
        Code/Game/Weapons/WeaponKind.hpp
        Code/Game/Weapons/UpgradePickup.cpp
        Code/Game/Weapons/UpgradePickup.hpp
        Code/Game/Weapons/WeaponUpgrade.cpp
        Code/Game/Weapons/WeaponUpgrade.hpp
)

add_library(CombatLearningGame STATIC ${GAME_SOURCES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Code" PREFIX "" FILES ${GAME_SOURCES})
target_include_directories(CombatLearningGame PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Code")
target_link_libraries(CombatLearningGame PUBLIC Engine2D)

# Play reports say which build they came from, and the browser build sends them to the
# play-data server named here (see Server/PlayData). Empty sends nothing.
set(PLAY_DATA_URL "" CACHE STRING "Where the browser build sends play reports; empty sends none")
set(RELAY_URL "wss://combatlearning-relay.josarasua-9c5.workers.dev" CACHE STRING
        "The multiplayer relay (Server/Relay); empty turns online play off")
execute_process(COMMAND git rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE GAME_GIT_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if (NOT GAME_GIT_COMMIT)
    set(GAME_GIT_COMMIT "unknown")
endif ()
target_compile_definitions(CombatLearningGame PRIVATE
        GAME_VERSION="${PROJECT_VERSION}-${GAME_GIT_COMMIT}"
        PLAY_DATA_URL="${PLAY_DATA_URL}"
        RELAY_URL="${RELAY_URL}")

add_executable(CombatLearning Code/Game/Main.cpp)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Code" PREFIX "" FILES Code/Game/Main.cpp)
target_link_libraries(CombatLearning PRIVATE CombatLearningGame)

if (MSVC)
    target_compile_options(CombatLearningGame PRIVATE /W4 /permissive-)
    target_compile_options(CombatLearning PRIVATE /W4 /permissive-)
else ()
    # The skill and weapon tables name only the fields that differ from the defaults.
    target_compile_options(CombatLearningGame PRIVATE -Wall -Wextra
            -Wno-missing-designated-field-initializers)
    target_compile_options(CombatLearning PRIVATE -Wall -Wextra)
endif ()

# Assets and screenshots are relative paths, so both the IDE and a bare shell need to start
# the game from the repository root.
set_target_properties(CombatLearning PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT CombatLearning)

# ---------------------------------------------------------------------------
# The browser build: index.html, index.js and index.wasm, ready to serve as a static site.
# ---------------------------------------------------------------------------
if (EMSCRIPTEN)
    set_target_properties(CombatLearning PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(CombatLearning PRIVATE
            "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/Web/Shell.html"
            -sFETCH=1)
    set_property(TARGET CombatLearning APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/Web/Shell.html")
    return()
endif ()

# ---------------------------------------------------------------------------
# Unit tests for the parts of the game that need no window: learning, loadout, weapons,
# the fixed timestep.
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.5.3
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(doctest)

enable_testing()

set(TEST_SOURCES
        Code/Tests/TestCombat.cpp
        Code/Tests/TestDeterminism.cpp
        Code/Tests/TestLearning.cpp
        Code/Tests/TestOnline.cpp
        Code/Tests/TestParty.cpp
        Code/Tests/TestWorld.cpp
        Code/Tests/TestLoadoutAndWeapons.cpp
        Code/Tests/TestsMain.cpp
)

add_executable(GameTests ${TEST_SOURCES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/Code" PREFIX "" FILES ${TEST_SOURCES})
target_link_libraries(GameTests PRIVATE CombatLearningGame doctest::doctest)

if (MSVC)
    target_compile_options(GameTests PRIVATE /W4 /permissive-)
else ()
    target_compile_options(GameTests PRIVATE -Wall -Wextra)
endif ()

include("${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake")
doctest_discover_tests(GameTests)
