#pragma once
#include <fstream>
#include <string>
#include <cassert>

#include "../../rapidjson/document.h"
#include "../../rapidjson/istreamwrapper.h"


class Config
{
public:

    bool Load(const std::wstring& path)
    {
        std::ifstream ifs(path);

        if (!ifs.is_open())
        {
            printf("config file open failed\n");
            return false;
        }

        rapidjson::IStreamWrapper isw(ifs);

        doc_.ParseStream(isw);

        if (doc_.HasParseError())
        {
            printf("config parse error\n");
            return false;
        }

        if (!doc_.IsObject())
        {
            printf("config root must be an object\n");
            return false;
        }

        return true;
    }

    std::string GetString(const char* key) const
    {
        return doc_[key].GetString();
    }

    int GetInt(const char* key) const
    {
        return doc_[key].GetInt();
    }

    bool GetBool(const char* key) const
    {
        return doc_[key].GetBool();
    }

private:

    rapidjson::Document doc_;
};

inline Config g_Config;
