#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Network/WebSocketConnection.hpp"
#include "Game/Network/LockstepInputs.hpp"
#include "Game/Run/CombatStyle.hpp"
#include "Game/Run/GameMode.hpp"
#include "Game/Run/Party.hpp"
#include "Game/Weapons/WeaponKind.hpp"

enum class OnlinePhase
{
    Connecting,
    Lobby,
    Playing,
    // Something ended it: the connection, a full room, or a player leaving mid-run.
    Over,
};

// Everything every machine needs to build the same run.
struct OnlineRunStart
{
    unsigned int m_seed = 0;
    GameMode m_mode = GameMode::Survival;
    CombatStyle m_style = CombatStyle::LearnByUse;
    std::vector<PlayerSetup> m_players;
    // Which of those players is this machine.
    int m_localSeat = 0;
};

//-----------------------------------------------------------------------------------------
// Playing over the internet, through the relay: the lobby (room code, who is in, their
// weapons, the host's mode and style), then lockstep during the run.
//
// Lockstep: each machine sends only its own player's commands, and a tick runs once every
// player's command for it has arrived, so all machines run the same ticks with the same
// commands and, the game being deterministic, see the same world. Every so often each
// machine also sends a fingerprint of its world; a mismatch means they have drifted apart.
//
// If anyone leaves mid-run the run cannot go on in step, so it ends for everyone.
//-----------------------------------------------------------------------------------------
class OnlineSession
{
public:
    static constexpr int MAX_PLAYERS = Party::MAX_PLAYERS;
    static constexpr int TICKS_PER_SEND = 2;
    static constexpr int TICKS_BETWEEN_FINGERPRINTS = 60;
    static constexpr int CODE_LENGTH = 4;
    // The same letters the relay accepts: no I, O, 0 or 1 to misread.
    static constexpr const char* CODE_LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

    // The host makes up a room code; anyone who types it joins.
    static std::unique_ptr<OnlineSession> Host(const std::string& relayUrl, WeaponKind weapon);
    static std::unique_ptr<OnlineSession> Join(const std::string& relayUrl, const String& code, WeaponKind weapon);
    static bool IsValidCode(const String& code);
    // Tells the others we have gone, so they need not wait to notice.
    ~OnlineSession();

    // Reads what arrived. Call once a frame.
    void Update();

    OnlinePhase GetPhase() const;
    const String& GetProblem() const;
    bool IsHost() const;
    const String& GetCode() const;
    int GetMyRelaySeat() const;
    // Who is in the lobby, by relay seat, and the weapon each picked.
    const std::map<int, WeaponKind>& GetLobby() const;
    GameMode GetMode() const;
    CombatStyle GetStyle() const;

    void ChooseWeapon(WeaponKind weapon);
    // Host only.
    void ChooseSettings(GameMode mode, CombatStyle style);
    void StartRun();
    // The run every machine is about to play, once, when it starts.
    std::optional<OnlineRunStart> TakeRunStart();

    int GetNextTick() const;
    bool IsNextTickReady() const;
    // Records this player's command (to be played INPUT_DELAY_TICKS later), sends it in
    // its turn, and hands back everyone's commands for the next tick.
    std::vector<PlayerCommand> AdvanceTick(const PlayerCommand& localCommand);
    // Sends commands made but not yet sent; call when waiting, so nobody waits on us.
    void FlushInputs();
    // Called after each tick with the world it made.
    void NoteFingerprint(int tick, uint64_t fingerprint);
    // The first tick at which another machine's world differed from ours.
    std::optional<int> GetDriftTick() const;

private:
    OnlineSession(const std::string& relayUrl, const String& code, bool isHost, WeaponKind weapon);
    static String MakeCode();
    void Connect();
    void Handle(const String& message);
    void HandleWelcome(const std::vector<String>& words);
    void HandleStart(const std::vector<String>& words);
    void HandleInputs(const std::vector<String>& words);
    void HandleFingerprint(const std::vector<String>& words);
    void SendSettings();
    void SendPick();
    void Send(const String& message);
    void End(const String& problem);
    void CompareFingerprint(int tick);

    std::string m_relayUrl;
    std::unique_ptr<WebSocketConnection> m_connection;
    OnlinePhase m_phase = OnlinePhase::Connecting;
    String m_problem;
    String m_code;
    bool m_isHost = false;
    int m_codeAttempts = 0;
    int m_myRelaySeat = -1;
    WeaponKind m_myWeapon = WeaponKind::Greatsword;
    std::map<int, WeaponKind> m_lobby;
    GameMode m_mode = GameMode::Survival;
    CombatStyle m_style = CombatStyle::LearnByUse;

    std::optional<OnlineRunStart> m_pendingStart;
    std::vector<int> m_relaySeatsInPartyOrder;
    int m_localPartySeat = 0;
    std::unique_ptr<LockstepInputs> m_inputs;
    int m_nextTick = 0;
    int m_firstUnsentTick = 0;
    std::vector<String> m_unsentCommands;
    std::map<int, uint64_t> m_localFingerprints;
    std::map<int, std::vector<uint64_t>> m_remoteFingerprints;
    std::optional<int> m_driftTick;
};
