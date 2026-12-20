#include "Game/PlayData/PlayDataSink.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>

#if defined(__EMSCRIPTEN__)
#include <cstring>
#include <emscripten/fetch.h>
#endif

#if !defined(PLAY_DATA_URL)
#define PLAY_DATA_URL ""
#endif

//-----------------------------------------------------------------------------------------
void PlayDataSink::Submit(const String& report)
{
    ++m_reportsThisSession;
#if defined(__EMSCRIPTEN__)
    if (m_isSharing && CanShare()) SendToServer(report);
#else
    SaveToFile(report);
    if (m_isSharing && CanShare()) SendToServer(report);
#endif
}

//-----------------------------------------------------------------------------------------
void PlayDataSink::SetSharing(bool isSharing)
{
    m_isSharing = isSharing;
}

//-----------------------------------------------------------------------------------------
bool PlayDataSink::IsSharing() const
{
    return m_isSharing && CanShare();
}

//-----------------------------------------------------------------------------------------
bool PlayDataSink::CanShare()
{
#if defined(__EMSCRIPTEN__)
    return PLAY_DATA_URL[0] != '\0';
#else
    // The desktop build keeps reports in files for now; sending from it needs an HTTP client.
    return false;
#endif
}

//-----------------------------------------------------------------------------------------
void PlayDataSink::SaveToFile(const String& report) const
{
    const std::filesystem::path folder = "PlayData";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error) return;

    const long long secondsSinceEpoch =
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    char name[64];
    std::snprintf(name, sizeof(name), "run-%lld-%d.json", secondsSinceEpoch, m_reportsThisSession);
    std::ofstream file(folder / name, std::ios::binary);
    file.write(report.c_str(), report.GetLength());
}

//-----------------------------------------------------------------------------------------
void PlayDataSink::SendToServer(const String& report) const
{
#if defined(__EMSCRIPTEN__)
    static const char* HEADERS[] = {"Content-Type", "application/json", nullptr};
    emscripten_fetch_attr_t attributes;
    emscripten_fetch_attr_init(&attributes);
    std::strcpy(attributes.requestMethod, "POST");
    attributes.attributes = EMSCRIPTEN_FETCH_LOAD_TO_MEMORY;
    attributes.requestHeaders = HEADERS;
    // The fetch reads the body after this returns, so it gets its own copy, freed when done.
    char* body = new char[report.GetLength() + 1];
    std::memcpy(body, report.c_str(), report.GetLength() + 1);
    attributes.requestData = body;
    attributes.requestDataSize = report.GetLength();
    attributes.userData = body;
    attributes.onsuccess = [](emscripten_fetch_t* fetch) {
        delete[] static_cast<char*>(fetch->userData);
        emscripten_fetch_close(fetch);
    };
    attributes.onerror = attributes.onsuccess;
    emscripten_fetch(&attributes, PLAY_DATA_URL);
#else
    (void)report;
#endif
}
