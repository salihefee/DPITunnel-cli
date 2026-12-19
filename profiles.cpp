#include "dpitunnel-cli.h"

#include "profiles.h"
#include "utils.h"

#include <iostream>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <unistd.h>

// Map contains net interface name to that apply profile and profile settings
std::map<std::string, struct Profile_s> Profiles;
extern struct Profile_s Profile;
extern struct Settings_perst_s Settings_perst;

std::string profile_state_file() {
    return Settings_perst.pid_file.empty() ? "" : Settings_perst.pid_file + ".profile";
}

// Lets other programs (the Android app) see which profile is active: writes our pid, the
// profile's name and the network it was chosen for, one per line, next to the pid file. Written
// to a temporary file and renamed, so readers never see half of it.
static void write_profile_state(const std::string &profile_name, const std::string &network) {
    std::string path = profile_state_file();
    if (path.empty())
        return;
    std::string temp = path + ".tmp";
    {
        std::ofstream file(temp, std::ios::trunc);
        if (!file)
            return;
        file << getpid() << '\n' << profile_name << '\n' << network << '\n';
    }
    std::rename(temp.c_str(), path.c_str());
}

void add_profile(std::string name, Profile_s profile) {
    Profiles[name] = profile;
}

int change_profile(const std::string &iface, const std::string &wifi_ap,
                   std::string *choosen_profile_name /*= NULL*/) {
    if (Profiles.empty())
        return 0;

    auto search = std::find_if(Profiles.begin(), Profiles.end(),
                               [iface, wifi_ap](const auto &element) -> bool {
                                   return wildcard_match(element.first.c_str(), (iface +
                                                                                 (wifi_ap.empty()
                                                                                  ? "" : (':' +
                                                                                          wifi_ap))).c_str());
                               });
    if (search != Profiles.end())
        Profile = search->second;
    else {
        search = Profiles.find("default");
        if (search != Profiles.end())
            Profile = search->second;
        else {
            std::cerr << "Failed to find profile" << std::endl;
            return -1;
        }
    }

    if (choosen_profile_name != NULL)
        *choosen_profile_name = search->first;

    write_profile_state(search->first, iface.empty() ? "" : iface + (wifi_ap.empty() ? "" : ':' + wifi_ap));

    return 0;
}
