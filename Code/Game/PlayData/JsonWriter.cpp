#include "Game/PlayData/JsonWriter.hpp"

#include <cmath>

//-----------------------------------------------------------------------------------------
void JsonWriter::BeginObject()
{
    StartValue(nullptr);
    m_text.Append("{");
    m_needsComma = false;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::BeginObject(const char* key)
{
    StartValue(key);
    m_text.Append("{");
    m_needsComma = false;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::EndObject()
{
    m_text.Append("}");
    m_needsComma = true;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::BeginArray(const char* key)
{
    StartValue(key);
    m_text.Append("[");
    m_needsComma = false;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::EndArray()
{
    m_text.Append("]");
    m_needsComma = true;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::Write(const char* key, const char* value)
{
    StartValue(key);
    AppendEscaped(value);
}

//-----------------------------------------------------------------------------------------
void JsonWriter::Write(const char* key, int value)
{
    StartValue(key);
    m_text.AppendFormat("%d", value);
}

//-----------------------------------------------------------------------------------------
void JsonWriter::Write(const char* key, float value)
{
    StartValue(key);
    if (!std::isfinite(value))
    {
        m_text.Append("null");
        return;
    }
    m_text.AppendFormat("%.2f", value);
}

//-----------------------------------------------------------------------------------------
void JsonWriter::Write(const char* key, bool value)
{
    StartValue(key);
    m_text.Append(value ? "true" : "false");
}

//-----------------------------------------------------------------------------------------
const String& JsonWriter::GetText() const
{
    return m_text;
}

//-----------------------------------------------------------------------------------------
void JsonWriter::StartValue(const char* key)
{
    if (m_needsComma) m_text.Append(",");
    m_needsComma = true;
    if (!key) return;
    AppendEscaped(key);
    m_text.Append(":");
}

//-----------------------------------------------------------------------------------------
void JsonWriter::AppendEscaped(const char* text)
{
    m_text.Append("\"");
    for (const char* character = text; *character; ++character)
    {
        switch (*character)
        {
        case '"': m_text.Append("\\\""); break;
        case '\\': m_text.Append("\\\\"); break;
        case '\n': m_text.Append("\\n"); break;
        default:
            if (static_cast<unsigned char>(*character) < 0x20) break;
            m_text.AppendFormat("%c", *character);
        }
    }
    m_text.Append("\"");
}
