#pragma once

#include "Engine/Core/String.hpp"

//-----------------------------------------------------------------------------------------
// Writes JSON text one piece at a time, putting the commas in. Each Begin needs its End.
//-----------------------------------------------------------------------------------------
class JsonWriter
{
public:
    void BeginObject();
    void BeginObject(const char* key);
    void EndObject();
    void BeginArray(const char* key);
    void EndArray();

    void Write(const char* key, const char* value);
    void Write(const char* key, int value);
    void Write(const char* key, float value);
    void Write(const char* key, bool value);

    const String& GetText() const;

private:
    void StartValue(const char* key);
    void AppendEscaped(const char* text);

    String m_text;
    bool m_needsComma = false;
};
