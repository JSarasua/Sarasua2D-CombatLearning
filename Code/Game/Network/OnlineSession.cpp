#include "Game/Network/OnlineSession.hpp"

#include <charconv>
#include <cstring>
#include <random>

#include "Game/Network/CommandCodec.hpp"

//-----------------------------------------------------------------------------------------
// Messages are words split by spaces (seats are relay seats in the lobby, party seats in a run):
//   welcome <seat> <code> <seats>    from the relay, on joining
//   joined <seat> / left <seat>      from the relay
//   full                             from the relay: the room is full or already playing
//   settings <mode> <style>          host: what the run will be
//   pick <seat> <weapon>             a player's weapon
//   start <seed> <mode> <style> <seat:weapon,...>   host: go, players in party order
//   in <seat> <first tick> <command> ...            commands for consecutive ticks
//   fp <seat> <tick> <fingerprint>                  a world fingerprint
//-----------------------------------------------------------------------------------------

//-----------------------------------------------------------------------------------------
static std::optional<int> ReadInt(const String& word)
{
    int value = 0;
    const std::string& text = word.GetAsStdString();
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) return std::nullopt;
    return value;
}

//-----------------------------------------------------------------------------------------
static std::optional<uint64_t> ReadHash(const String& word)
{
    uint64_t value = 0;
    const std::string& text = word.GetAsStdString();
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value, 16);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) return std::nullopt;
    return value;
}

//-----------------------------------------------------------------------------------------
template <typename Enum>
static std::optional<Enum> ReadEnum(const String& word, int count)
{
    const std::optional<int> value = ReadInt(word);
    if (!value || *value < 0 || *value >= count) return std::nullopt;
    return static_cast<Enum>(*value);
}

//-----------------------------------------------------------------------------------------
std::unique_ptr<OnlineSession> OnlineSession::Host(const std::string& relayUrl, WeaponKind weapon)
{
    return std::unique_ptr<OnlineSession>(new OnlineSession(relayUrl, MakeCode(), true, weapon));
}

//-----------------------------------------------------------------------------------------
std::unique_ptr<OnlineSession> OnlineSession::Join(const std::string& relayUrl, const String& code, WeaponKind weapon)
{
    return std::unique_ptr<OnlineSession>(new OnlineSession(relayUrl, code.GetUpper(), false, weapon));
}

//-----------------------------------------------------------------------------------------
bool OnlineSession::IsValidCode(const String& code)
{
    if (code.GetLength() != CODE_LENGTH) return false;
    for (int index = 0; index < code.GetLength(); ++index)
    {
        if (!std::strchr(CODE_LETTERS, code.GetUpper()[index])) return false;
    }
    return true;
}

//-----------------------------------------------------------------------------------------
OnlineSession::OnlineSession(const std::string& relayUrl, const String& code, bool isHost, WeaponKind weapon)
    : m_relayUrl(relayUrl)
    , m_code(code)
    , m_isHost(isHost)
    , m_myWeapon(weapon)
{
    if (relayUrl.empty())
    {
        End("This build has no multiplayer server set (RELAY_URL)");
        return;
    }
    Connect();
}

//-----------------------------------------------------------------------------------------
OnlineSession::~OnlineSession()
{
    Send("bye");
}

//-----------------------------------------------------------------------------------------
String OnlineSession::MakeCode()
{
    std::random_device device;
    const int letterCount = static_cast<int>(std::strlen(CODE_LETTERS));
    String code;
    for (int index = 0; index < CODE_LENGTH; ++index)
    {
        code += CODE_LETTERS[device() % letterCount];
    }
    return code;
}

//-----------------------------------------------------------------------------------------
void OnlineSession::Connect()
{
    m_phase = OnlinePhase::Connecting;
    if (m_connection) m_connection->Send("bye");
    m_connection.reset();
    m_connection = std::make_unique<WebSocketConnection>(m_relayUrl + "/rooms/" + m_code.GetAsStdString() + "/ws");
}

//-----------------------------------------------------------------------------------------
void OnlineSession::Update()
{
    if (m_phase == OnlinePhase::Over || !m_connection) return;
    for (const std::string& message : m_connection->TakeReceived())
    {
        Handle(message);
        if (m_phase == OnlinePhase::Over) return;
    }
    if (m_connection->GetState() == WebSocketConnection::State::Closed)
    {
        const String problem = m_connection->GetProblem();
        End(problem.IsEmpty() ? String("Lost the connection to the server") : "Lost the connection: " + problem);
    }
}

//-----------------------------------------------------------------------------------------
void OnlineSession::Handle(const String& message)
{
    const std::vector<String> words = message.Split(' ');
    if (words.empty()) return;
    const String& kind = words[0];

    if (kind == "welcome")
    {
        HandleWelcome(words);
    }
    else if (kind == "full")
    {
        End(m_isHost ? String("Could not make a room; try again") : String("That room is full or already playing"));
    }
    else if (kind == "joined" && words.size() == 2)
    {
        if (const std::optional<int> seat = ReadInt(words[1])) m_lobby.emplace(*seat, WeaponKind::Greatsword);
        // Bring the newcomer up to date.
        if (m_isHost) SendSettings();
        SendPick();
    }
    else if (kind == "left" && words.size() == 2)
    {
        const std::optional<int> seat = ReadInt(words[1]);
        if (!seat) return;
        if (m_phase == OnlinePhase::Playing)
        {
            End("A player left, so the run had to end");
            return;
        }
        m_lobby.erase(*seat);
        if (*seat == 0 && !m_isHost) End("The host left");
    }
    else if (kind == "settings" && words.size() == 3)
    {
        const std::optional<GameMode> mode = ReadEnum<GameMode>(words[1], GAME_MODE_COUNT);
        const std::optional<CombatStyle> style = ReadEnum<CombatStyle>(words[2], COMBAT_STYLE_COUNT);
        if (mode) m_mode = *mode;
        if (style) m_style = *style;
    }
    else if (kind == "pick" && words.size() == 3)
    {
        const std::optional<int> seat = ReadInt(words[1]);
        const std::optional<WeaponKind> weapon = ReadEnum<WeaponKind>(words[2], WEAPON_KIND_COUNT);
        if (seat && weapon) m_lobby[*seat] = *weapon;
    }
    else if (kind == "start")
    {
        HandleStart(words);
    }
    else if (kind == "in")
    {
        HandleInputs(words);
    }
    else if (kind == "fp")
    {
        HandleFingerprint(words);
    }
}

//-----------------------------------------------------------------------------------------
void OnlineSession::HandleWelcome(const std::vector<String>& words)
{
    if (words.size() != 4) return;
    const std::optional<int> seat = ReadInt(words[1]);
    if (!seat) return;

    // A made-up code that someone else is already using: make another.
    constexpr int MAX_CODE_ATTEMPTS = 5;
    if (m_isHost && *seat != 0)
    {
        if (++m_codeAttempts >= MAX_CODE_ATTEMPTS)
        {
            End("Could not make a room; try again");
            return;
        }
        m_code = MakeCode();
        Connect();
        return;
    }

    // The host always holds the first seat, so a joiner given it found an empty room.
    if (!m_isHost && *seat == 0)
    {
        End("There is no game with that code");
        return;
    }

    m_myRelaySeat = *seat;
    m_lobby.clear();
    for (const String& each : words[3].Split(','))
    {
        if (const std::optional<int> other = ReadInt(each)) m_lobby.emplace(*other, WeaponKind::Greatsword);
    }
    m_lobby[m_myRelaySeat] = m_myWeapon;
    m_phase = OnlinePhase::Lobby;
    SendPick();
    if (m_isHost) SendSettings();
}

//-----------------------------------------------------------------------------------------
void OnlineSession::HandleStart(const std::vector<String>& words)
{
    if (words.size() != 5 || m_phase != OnlinePhase::Lobby) return;
    const std::optional<int> seed = ReadInt(words[1]);
    const std::optional<GameMode> mode = ReadEnum<GameMode>(words[2], GAME_MODE_COUNT);
    const std::optional<CombatStyle> style = ReadEnum<CombatStyle>(words[3], COMBAT_STYLE_COUNT);
    if (!seed || !mode || !style) return;

    OnlineRunStart start;
    start.m_seed = static_cast<unsigned int>(*seed);
    start.m_mode = *mode;
    start.m_style = *style;
    m_relaySeatsInPartyOrder.clear();
    for (const String& entry : words[4].Split(','))
    {
        const std::vector<String> parts = entry.Split(':');
        if (parts.size() != 2) return;
        const std::optional<int> relaySeat = ReadInt(parts[0]);
        const std::optional<WeaponKind> weapon = ReadEnum<WeaponKind>(parts[1], WEAPON_KIND_COUNT);
        if (!relaySeat || !weapon) return;
        if (*relaySeat == m_myRelaySeat) start.m_localSeat = static_cast<int>(start.m_players.size());
        m_relaySeatsInPartyOrder.push_back(*relaySeat);
        start.m_players.push_back(PlayerSetup{*weapon, *style});
    }
    if (start.m_players.empty() || static_cast<int>(start.m_players.size()) > MAX_PLAYERS) return;

    m_localPartySeat = start.m_localSeat;
    m_inputs = std::make_unique<LockstepInputs>(static_cast<int>(start.m_players.size()));
    m_nextTick = 0;
    m_firstUnsentTick = LockstepInputs::INPUT_DELAY_TICKS;
    m_unsentCommands.clear();
    m_pendingStart = start;
    m_phase = OnlinePhase::Playing;
}

//-----------------------------------------------------------------------------------------
void OnlineSession::HandleInputs(const std::vector<String>& words)
{
    if (words.size() < 4 || !m_inputs) return;
    const std::optional<int> seat = ReadInt(words[1]);
    const std::optional<int> firstTick = ReadInt(words[2]);
    if (!seat || !firstTick) return;
    for (size_t index = 3; index < words.size(); ++index)
    {
        const std::optional<PlayerCommand> command = CommandCodec::Decode(words[index]);
        if (!command) return;
        m_inputs->Add(*seat, *firstTick + static_cast<int>(index - 3), *command);
    }
}

//-----------------------------------------------------------------------------------------
void OnlineSession::HandleFingerprint(const std::vector<String>& words)
{
    if (words.size() != 4) return;
    const std::optional<int> tick = ReadInt(words[2]);
    const std::optional<uint64_t> fingerprint = ReadHash(words[3]);
    if (!tick || !fingerprint) return;
    m_remoteFingerprints[*tick].push_back(*fingerprint);
    CompareFingerprint(*tick);
}

//-----------------------------------------------------------------------------------------
OnlinePhase OnlineSession::GetPhase() const
{
    return m_phase;
}

//-----------------------------------------------------------------------------------------
const String& OnlineSession::GetProblem() const
{
    return m_problem;
}

//-----------------------------------------------------------------------------------------
bool OnlineSession::IsHost() const
{
    return m_isHost;
}

//-----------------------------------------------------------------------------------------
const String& OnlineSession::GetCode() const
{
    return m_code;
}

//-----------------------------------------------------------------------------------------
int OnlineSession::GetMyRelaySeat() const
{
    return m_myRelaySeat;
}

//-----------------------------------------------------------------------------------------
const std::map<int, WeaponKind>& OnlineSession::GetLobby() const
{
    return m_lobby;
}

//-----------------------------------------------------------------------------------------
GameMode OnlineSession::GetMode() const
{
    return m_mode;
}

//-----------------------------------------------------------------------------------------
CombatStyle OnlineSession::GetStyle() const
{
    return m_style;
}

//-----------------------------------------------------------------------------------------
void OnlineSession::ChooseWeapon(WeaponKind weapon)
{
    m_myWeapon = weapon;
    if (m_phase != OnlinePhase::Lobby) return;
    m_lobby[m_myRelaySeat] = weapon;
    SendPick();
}

//-----------------------------------------------------------------------------------------
void OnlineSession::ChooseSettings(GameMode mode, CombatStyle style)
{
    if (!m_isHost || (m_mode == mode && m_style == style)) return;
    m_mode = mode;
    m_style = style;
    if (m_phase == OnlinePhase::Lobby) SendSettings();
}

//-----------------------------------------------------------------------------------------
void OnlineSession::StartRun()
{
    if (!m_isHost || m_phase != OnlinePhase::Lobby) return;
    std::random_device device;
    // Kept within int so it reads back the same on every machine.
    const int seed = static_cast<int>(device() & 0x7FFFFFFF);
    String players;
    for (const auto& [seat, weapon] : m_lobby)
    {
        if (!players.IsEmpty()) players += ',';
        players.AppendFormat("%d:%d", seat, static_cast<int>(weapon));
    }
    const String message = String::Format("start %d %d %d %s", seed, static_cast<int>(m_mode),
                                          static_cast<int>(m_style), players.c_str());
    Send(message);
    Handle(message);
}

//-----------------------------------------------------------------------------------------
std::optional<OnlineRunStart> OnlineSession::TakeRunStart()
{
    std::optional<OnlineRunStart> start = m_pendingStart;
    m_pendingStart.reset();
    return start;
}

//-----------------------------------------------------------------------------------------
int OnlineSession::GetNextTick() const
{
    return m_nextTick;
}

//-----------------------------------------------------------------------------------------
bool OnlineSession::IsNextTickReady() const
{
    return m_phase == OnlinePhase::Playing && m_inputs && m_inputs->HasAll(m_nextTick);
}

//-----------------------------------------------------------------------------------------
std::vector<PlayerCommand> OnlineSession::AdvanceTick(const PlayerCommand& localCommand)
{
    m_inputs->Add(m_localPartySeat, m_nextTick + LockstepInputs::INPUT_DELAY_TICKS, localCommand);
    m_unsentCommands.push_back(CommandCodec::Encode(localCommand));
    if (static_cast<int>(m_unsentCommands.size()) >= TICKS_PER_SEND) FlushInputs();

    std::vector<PlayerCommand> commands = m_inputs->Take(m_nextTick);
    ++m_nextTick;
    return commands;
}

//-----------------------------------------------------------------------------------------
void OnlineSession::FlushInputs()
{
    if (m_unsentCommands.empty()) return;
    String message = String::Format("in %d %d", m_localPartySeat, m_firstUnsentTick);
    for (const String& command : m_unsentCommands)
    {
        message += ' ';
        message += command;
    }
    Send(message);
    m_firstUnsentTick += static_cast<int>(m_unsentCommands.size());
    m_unsentCommands.clear();
}

//-----------------------------------------------------------------------------------------
void OnlineSession::NoteFingerprint(int tick, uint64_t fingerprint)
{
    if (tick % TICKS_BETWEEN_FINGERPRINTS != 0) return;
    m_localFingerprints[tick] = fingerprint;
    Send(String::Format("fp %d %d %llx", m_localPartySeat, tick, static_cast<unsigned long long>(fingerprint)));
    CompareFingerprint(tick);
}

//-----------------------------------------------------------------------------------------
void OnlineSession::CompareFingerprint(int tick)
{
    const auto local = m_localFingerprints.find(tick);
    const auto remote = m_remoteFingerprints.find(tick);
    if (local == m_localFingerprints.end() || remote == m_remoteFingerprints.end()) return;
    for (uint64_t fingerprint : remote->second)
    {
        if (fingerprint != local->second && (!m_driftTick || tick < *m_driftTick)) m_driftTick = tick;
    }
    // Every other player has reported this tick: nothing more to compare.
    if (static_cast<int>(remote->second.size()) >= static_cast<int>(m_relaySeatsInPartyOrder.size()) - 1)
    {
        m_localFingerprints.erase(local);
        m_remoteFingerprints.erase(remote);
    }
}

//-----------------------------------------------------------------------------------------
std::optional<int> OnlineSession::GetDriftTick() const
{
    return m_driftTick;
}

//-----------------------------------------------------------------------------------------
void OnlineSession::SendSettings()
{
    Send(String::Format("settings %d %d", static_cast<int>(m_mode), static_cast<int>(m_style)));
}

//-----------------------------------------------------------------------------------------
void OnlineSession::SendPick()
{
    if (m_myRelaySeat < 0) return;
    Send(String::Format("pick %d %d", m_myRelaySeat, static_cast<int>(m_myWeapon)));
}

//-----------------------------------------------------------------------------------------
void OnlineSession::Send(const String& message)
{
    if (m_connection) m_connection->Send(message);
}

//-----------------------------------------------------------------------------------------
void OnlineSession::End(const String& problem)
{
    m_phase = OnlinePhase::Over;
    m_problem = problem;
}
