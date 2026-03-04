/*
    Config module for LocalAnchor
*/

#include "laconfig.hpp"

#include <fstream>

#include <SharedCppLib2/logt.hpp>
#include <SharedCppLib2/platform.hpp>

namespace la {

Mode strToMode(const std::string &modeStr)
{
    static const std::map<std::string, Mode> modeMap = {
        { "None", Mode::None },
        { "Default", Mode::Default },
        { "DirectoryMatch", Mode::DirectoryMatch },
    };
    auto it = modeMap.find(modeStr);
    if(it != modeMap.end()) {
        return it->second;
    } else {
        return Mode::None;
    }
}


void config::read(const fs::path &filepath)
{
    LOGT_LOCAL("la::config::read");
    if(!m_ini.loadFromFile(filepath)) {
        logt.fatal() << "Cannot read config file: " << filepath.string();
        logt::exit(1);
    }

    mode = strToMode(m_ini.getValue("Settings", "Mode"));

    switch(mode) {
        case Mode::Default: // default mode, no extra rules
        {
            break;
        }
        case Mode::DirectoryMatch: // directory match mode
        {
            std::stringlist _execMatchRulesL = std::stringlist::xsplit(m_ini.getValue("Matching", "ExecutableMatchRules"), ";;", "[[", "]]", true);
            exeMatchRules.clear();
            for(const auto& ruleStr : _execMatchRulesL) {
                try {
                    exeMatchRules.emplace_back(ruleStr);
                } catch (const std::regex_error& e) {
                    logt.error() << "Invalid regex in ExecutableMatchRules: " << ruleStr << " (" << e.what() << ")";
                }
            }
            break;
        }
        case Mode::None:
        default:
            logt.fatal() << "Unknown mode in config file: " << m_ini.getValue("Settings", "Mode");
            logt::exit(1);
    }

    // general keys that exists in all modes
    execParams = std::stringlist::unpack(m_ini.getValue("Execute", "ExecutableParameters"));

    wrapCommand = m_ini.getValue("Execute", "WrapCommand");

    requestAdmin = m_ini.getValueAsBool("Settings", "RequestAdmin", false);


    // If Environment section exists, load the values into environment variables
    // They will also later be available in the translation process (may be removed)
    if(m_ini.hasSection("Environment")) {
        // Load environment variables
        for (const auto& [key, value] : m_ini["Environment"]) {
            platform::set_env(key, value);
        }
    }

    // Advanced settings
    if(m_ini.hasSection("Advanced")) {
        // These setting can not take effect currently, but are reserved for future use
        advanced.LaunchAsUser = m_ini.getValueAsIntegerOptional<sid_t>("Advanced", "LaunchAsUser");
    }

}

// void config::write(const fs::path &filepath) const
// {
//     LOGT_LOCAL("la::config::write");
// }


} // namespace la