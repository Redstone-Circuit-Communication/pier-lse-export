#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace bridge {
using Json = nlohmann::json;
struct Target {
    std::string ns, name;
    bool operator==(Target const&) const = default;
};
using Handler = Json (*)(std::string const&, Json const&);

namespace remote {
bool onServerThread();
bool expose(std::string const& name, Handler handler);
void remove(std::string const& name);
bool exists(Target const& target);
Json call(Target const& target, Json const& args);
} // namespace remote
} // namespace bridge
