// =================================================================================
// Filename:    EngineConfigs.h
// Description: configs container for the engine
//
// Revising:    27.11.22
// =================================================================================
#pragma once

#include <log.h>
#include <string>
#include <map>
#include <typeinfo>


namespace Core
{

class EngineConfigs
{
public:
    EngineConfigs();
    ~EngineConfigs();

    EngineConfigs(EngineConfigs& other) = delete;   // should not be cloneable
    void operator=(const EngineConfigs&) = delete;  // should not be assignable


    bool LoadSettingsFromFile(const char* path);

    // get a setting value in a particular type
    int         GetInt   (const char* key) const;
    float       GetFloat (const char* key) const;
    bool        GetBool  (const char* key) const;
    const char* GetStr   (const char* key) const;

    // for string source type we use this function for updating some setting by a key
    void UpdateSettingByKey(const char* key, const std::string & src);

    // for simple source types (int, float, bool, etc.) we use this function for
    // updating some setting by a key
    template<typename T>
    void UpdateSettingByKey(const char* key, T src);

private:
    std::map<std::string, std::string> settingsList_;
};


//---------------------------------------------------------
// Desc:  update a setting parameter with new value by a particular key
//---------------------------------------------------------
template<typename T>
void EngineConfigs::UpdateSettingByKey(const char* key, T val)
{
    if (!key || key[0] == '\0')
    {
        LogErr(LOG, "input key is empty!");
        return;
    }

    if (!settingsList_.contains(key))
    {
        LogErr(LOG, "there is no such a key in configs: %s", key);
        return;
    }

    const std::type_info& valType = typeid(val);

    // check if the src type is allowed
    if ((valType == typeid(float)) ||
        (valType == typeid(bool)) ||
        (valType == typeid(int)))
    {
        settingsList_[key] = std::to_string(val);
    }
    // we have wrong type
    else
    {
        const char* typeName = typeid(T).name();
        LogErr(LOG, "failed to set key (%s): wrong input value type: %s", key, typeName);
    }
}

} // namespace Core
