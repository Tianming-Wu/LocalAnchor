/*
    Config module for LocalAnchor

    This file contains the implementation of configuration file parsing.
*/
#pragma once

#include <string>
#include <regex>
#include <filesystem>

#include <SharedCppLib2/ini.hpp>
#include <SharedCppLib2/stringlist.hpp>

namespace fs = std::filesystem;

namespace la {

typedef std::regex rule;
typedef std::vector<rule> rules;

typedef unsigned long long sid_t;

enum class Mode {
    None,
    Default,
    DirectoryMatch,
};

Mode strToMode(const std::string& modeStr);

class config {
public:

    void read(const fs::path& filepath);
    // void write(const fs::path& filepath) const;

    Mode mode;
    rules exeMatchRules;
    std::stringlist execParams;

    std::string wrapCommand;
    bool requestAdmin;

    struct {
        std::optional<sid_t> LaunchAsUser = std::nullopt;
    } advanced;

private:
    mutable ini m_ini;
};

// Base configuration for path settings
class base_config {
public:

    std::filesystem::path userProfileDir, globalProfileDir; // Override default profile directory
};

} // namespace la