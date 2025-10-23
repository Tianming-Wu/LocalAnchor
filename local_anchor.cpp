
#include <stdlib.h>
#include <string>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <bitset>
#include <regex>
#include <stdexcept>
#include <vector>


#ifdef LINUX
    #include <unistd.h>
#endif

#include <SharedCppLib2/platform.hpp>
#include <SharedCppLib2/ansiio.hpp>
#include <SharedCppLib2/stringlist.hpp>

// extern char** environ;

namespace fs = std::filesystem;

int start_process(const std::string& command, const std::string& working_dir);

template <typename _Te>
    void werr(_Te except)
    {
        std::cerr << "[LocalAnchor] ERROR: " << except.what() << std::endl;
    }

bool smatch(char c, std::string mat) {
    for(char cs : mat) if(c == cs) return true;
    return false;
}

class Config
{
    long data; //for bitset
    std::bitset<64> bs;
    struct envdata { std::string name, value; };
    std::vector<envdata> environ_s;

    int argc; char **argv;
public:

    Config(int argc, char ** argv)
        :argc(argc), argv(argv)
    {}

    std::string exedir, execdir, execparam, package, execmatch; // target dir, execute dir, execute param, match pattern
    std::stringlist launcherargs; // available as ${LAUNCHER_ARGS}

    void read(std::ifstream& ifs) {
        std::string line; 
        for(int i = 0; i < 6; i++) {
            getline(ifs, line);
            switch(i) {
                case 0: { // a long number of modes.
                    try {
                        data = std::stol(line);
                    } catch(...) {
                        data = 0;
                    };
                    break;
                }
                case 1: { // the directory to search. "." if empty.
                    exedir = line.empty()?("."):(line);
                    break;
                }
                case 2: { // the 'current direcory'
                    execdir = line.empty()?("."):(line);
                    break;
                }
                case 3: { // param to append
                    execparam = line;
                    break;
                }
                case 4: { //package command
                    package = line;
                    break;
                }
                case 5: { // regex pattern
                    execmatch = line;
                    break;
                }
            }
        }
    }

    // This function is the "search_and_replace" structure, another option is linear processing.
    // It's hard to tell which one is better, and I am confident for both methods.
    std::string translate(std::string in, int mode = 0) {
        size_t lpos = 0, pos;
        std::regex vpattern ("[A-Za-z0-9_:]*");
        while((pos = in.find('$', lpos)) != std::string::npos) { // translate all variables.
            if (pos >= 1 && in[pos-1] == '\\') { // skip special characters
                lpos = pos+1;
                std::cout << "Skipping \\$ at " << std::textcolor(std::tYellow) << pos << std::clearcolor << std::endl; 
                continue;
            }

            if(in[pos+1] != '{')
                throw std::runtime_error("Wrong varient format: '$' must be followed with '{}'.");

            size_t poslb = pos + 1, posrb = in.find("}", pos);

            if (posrb == std::string::npos)
                throw std::runtime_error("Wrong varient format: bracket '{' not closed.");

            std::string varient_name = in.substr(poslb+1, posrb-poslb-1), replace_string = "";

            if(!std::regex_match(varient_name, vpattern))
                throw std::runtime_error("Wrong varient format. Varient name can only include A-Z,a-z,0-9,\"_\"");

            if(varient_name == "LAUNCHER_DIR") replace_string = platform::executable_dir().string();
            else if(varient_name == "LAUNCHER_EXE") replace_string = platform::executable_path().string();
            else if(varient_name == "LAUNCHER_CMD") replace_string = fs::absolute(fs::path(argv[0])).string();
            else if(varient_name == "LAUNCHER_ARGS") replace_string = launcherargs.join();
            else if(varient_name.substr(0,14) == "LAUNCHER_ARGS:") {
                try {
                    int ind = std::stoi(varient_name.substr(14));
                    replace_string = launcherargs.vat(ind);
                } catch(...) {
                    replace_string = launcherargs.join();
                }
            }
            else { //Search system environment variable.

                ///TODO: This is temporary disabled because it doesn't work on windows.
                
                // if(environ_s.empty()) { // build the cache if not set.
                //     const char *** env_ = environ();
                //     for(int i = 0; environ[i]; i++) {
                //         std::string envd = environ[i];
                //         size_t posx = envd.find("=");
                //         std::string name = envd.substr(0, posx), value = envd.substr(posx+1);
                //         environ_s.push_back(envdata { name, value });
                //     }
                // }
                // for(envdata d : environ_s) {
                //     if(d.name == varient_name) {
                //         replace_string = d.value;
                //         break;
                //     }
                // }
            }

            size_t vsize = posrb-pos+1;
            in.replace(pos, vsize, replace_string);
            // lpos = pos+replace_string.length();
            lpos = pos; // This allows ${...} in variables to be unpacked 'recursively'.
        }

        lpos = 0; std::string replace; replace.reserve(1);
        while((pos = in.find("\\", lpos)) != std::string::npos) {
            if(smatch(in.at(pos+1), "\\$ntb")) {
                switch(in[pos+1]) {
                    case '\\':{ replace = '\\'; break; }
                    case 'n': { replace = '\n'; break; }
                    case 't': { replace = '\t'; break; }
                    case 'b': { replace = '\b'; break; }
                    default: {
                        replace = in[pos+1];
                    }
                }
                in.replace(pos, 2, replace);
            }
            lpos = pos+1;
        }
        return in;
    }
};



int main(int argc, char **argv)
{
    fs::path exePath = platform::executable_path();
    fs::path cmdPath = fs::path(argv[0]);

    Config cfg(argc, argv);

    bool test = false, recursive = false;

    if(argc != 1) {
        std::string f = argv[1];
        if(f == "-n" || f == "--new-profile") {
            if(argc < 8) {
                std::cout << "Value count error. See " << exePath.filename().string() << " -h (--help)." << std::endl;
            } else {
                bool use_symlink = false;
                if(argc > 8) { // <create_options>
                    for(int ft = 9; ft < argc; ft++) {
                        std::string f1 = argv[ft];
                        if (f1 == "-s" || f1 == "--symlink") {
                            use_symlink = true;
                        } else {
                            std::cout << "[LocalAnchor] ERROR: Unknown create_option: \"" << f1 << "\"" << std::endl;
                            return 1;
                        }
                    }
                }

                std::ofstream ofs((fs::path(argv[2]) / argv[3]).string() + ".lan");
                if (!ofs) {
                    std::cerr << "[LocalAnchor] ERROR: Cannot create new config file." << std::endl;
                    return 1;
                }

                ofs << "0\n";
                for (int i = 4; i < 8; i++)
                    ofs << argv[i] << '\n';
                ofs << argv[8];
                ofs.close();

                if(use_symlink) {
                    fs::create_symlink(exePath, fs::path(argv[2])/argv[3]);
                } else {
                    fs::copy_file(exePath, fs::path(argv[2])/argv[3]);
                }
            }
            return 0;
        } else if(f == "-h" || f == "--help") {
            std::ifstream ifs(exePath.string()+".1");
            if(!ifs) {
                std::cerr << "Cannot find help file ([executable].1), refer to original \"local_anchor.1\"." << std::endl;
            }
            std::string content;
            while(getline(ifs, content))
                std::cout << content << '\n';
            std::cout << std::flush;
            return 0;
        } else if(f == "-a" || f == "--arguments") {
            cfg.launcherargs.from(argc, argv, 2);
        } else if(f == "-t" || f == "--test") {
            test = true;
        } else if(f == "-r" || f == "--recursive") {
            recursive = true;
        } else if(f == "-v" || f == "--version") {
            std::ifstream ifs(exePath.string() + ".1");
            if (!ifs) {
                std::cerr << "Cannot find help file ([executable].1), refer to original \"local_anchor.1\"." << std::endl;
            }
            std::string content;
            for(int i = 0; i < 4; i++) {
                getline(ifs, content);
                std::cout << content << '\n';
            }
            std::cout << std::flush;
            return 0;
        } else {
            std::cout << "Unknown option \"" << f << "\"\nValid options are:\n\t-n, --new-profile [path] [name] [exepath] [execpath] [param] [package] [match] <create_options>\n\t\tCreate a new profile.\n\n\t-h, --help\n\t\tDisplay help.\n\n\t-a, --arguments\n\t\tArguments to be available as variable ${LAUNCHER_ARGS}\n\nFor more options, see help(--help)" << std::endl;
            return 1;
        }
    }

    // Doesn't allow to function when filename is local_anchor.
    if(cmdPath.filename().string() == "local_anchor") {
        std::cout << "Note: Running original LocalAnchor is not allowed.\nYou need to create a profile (--new-profile). See Help(--help)." << std::endl;
        return 0;
    }

    if(!fs::exists(cmdPath.string() + ".lan")) {
        std::cerr << "[LocalAnchor] ERROR: Config file doesn't exist." << std::endl;
        return 1;
    }

    std::ifstream ifs(cmdPath.string() + ".lan");
    if(!ifs) {
        std::cerr << "[LocalAnchor] ERROR: Cannot open config file." << std::endl;
        return 1;
    }

    cfg.read(ifs);
    ifs.close();

    if(test) {
        try{
            std::cout << "exedir:    " << cfg.translate(cfg.exedir) << "\nexecdir:   " << cfg.translate(cfg.execdir)
            << "\nexecparam: " << cfg.translate(cfg.execparam) << "\npackage:   " << cfg.translate((cfg.package)) << "\nmatch:     " << cfg.execmatch << std::endl;

        } catch (std::runtime_error e) {
            std::cerr << "[LocalAnchor] ERROR: Translate failed: " << e.what() << std::endl;
            return 1;
        }
        return 0;
    }

    std::regex pattern;
    try {
        pattern = std::regex(cfg.execmatch);
    }
    catch (std::regex_error e) {
        werr(e);
        return 1;
    }

    fs::path target = "";
    if(!recursive) {
        for(const auto& entry : fs::directory_iterator(cfg.translate(cfg.exedir))) {
            if(entry.is_regular_file() && std::regex_match(entry.path().filename().string(), pattern)) {
                target = entry.path();
            }
        }
    } else {
        for (const auto &entry : fs::recursive_directory_iterator(cfg.translate(cfg.exedir))) {
            if (entry.is_regular_file() && std::regex_match(entry.path().filename().string(), pattern)) {
                target = entry.path();
            }
        }
    }
    

    if (target.empty()) {
        std::cerr << "[LocalAnchor] ERROR: Cannot found valid executable." << std::endl;
        return 1;
    }

    target = fs::absolute(target);

    std::string command_to_execute = cfg.translate(cfg.package) + std::string(cfg.package.empty()?"":" ")
        + target.string() + std::string(cfg.execparam.empty()?"":" ") + cfg.translate(cfg.execparam);

    start_process(command_to_execute, cfg.translate(cfg.execdir));

    return 0;
}

/*
Local Anchor Project 2024.11

Config file ([executable_name].lan)
 - a long numeric value, as a bitset that contains multiple boolean configs.
 - the target directory to search the executable.
 - the 'current directory' to execute the executable.
 - execute param to be given (append).
 - package command. for example, as "java -jar" will execute "java -jar [exec] [param]"
 - regex pattern to match.



*/
