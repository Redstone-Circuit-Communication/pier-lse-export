#include "Remote.h"
#include <sdk/abi.h>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>

extern "C" bool pier_main_v3(PierApi const*, PierModHandle, PierModVTable*);
using namespace bridge;
namespace {
int checks;
#define CHECK(expr)                                                                                               \
    do {                                                                                                          \
        ++checks;                                                                                                 \
        if (!(expr)) {                                                                                            \
            std::cerr << "failed line " << __LINE__ << ": " #expr << '\n';                                        \
            std::exit(1);                                                                                         \
        }                                                                                                         \
    } while (false)
std::map<std::string, Handler> methods;
bool server = true, script = true;
Json lastArgs, response;
PierEventCb eventCb, stopCb;
PierBusCb busCb;
PierTaskCb task;
void *eventUser, *busUser;
struct Provider {
    PierServiceCb cb;
    void* user;
};
std::map<std::string, Provider> providers;
std::map<uint64_t, std::string> services;
uint64_t seq;
int priority;
std::string text(PierStr s) {
    return {s.ptr, s.len};
}
PierStr str(std::string_view s) {
    return {s.data(), s.size()};
}
void save(void* ctx, PierStr s) {
    *static_cast<std::string*>(ctx) = text(s);
}
Json run(std::string name, Json args = Json::array()) {
    return methods.at(name)(name, args);
}

PierApi host() {
    PierApi h{};
    h.struct_size = sizeof(h);
    h.abi_version = PIER_ABI_VERSION;
    h.layout = PIER_ABI_LAYOUT;
    h.log = [](void*, int32_t, PierStr) {};
    h.list_events_checked = [](void* ctx, PierStrSink sink) {
        for (auto id : {"PlayerChangeGameModeEvent", "ll::event::PlayerChatEvent", "PlayerChangeGameModeEvent",
                        "custom::PlayerChangeGameModeEvent"})
            sink(ctx, str(id));
        return true;
    };
    h.subscribe_event = [](void*, PierStr id, int32_t p, PierEventCb cb, void* user) -> void* {
        if (text(id) == "ll::event::ServerStoppingEvent" && !user) {
            stopCb = cb;
            return &stopCb;
        }
        eventCb = cb;
        eventUser = user;
        priority = p;
        return user;
    };
    h.unsubscribe_event = [](void*, void* handle) {
        if (handle == &stopCb) {
            stopCb = nullptr;
            return true;
        }
        eventCb = nullptr;
        return true;
    };
    h.bus_subscribe = [](void*, PierStr, PierBusCb cb, void* user) -> uint64_t {
        busCb = cb;
        busUser = user;
        return 7;
    };
    h.bus_unsubscribe = [](void*, uint64_t id) {
        busCb = nullptr;
        return id == 7;
    };
    h.bus_publish = [](void*, PierStr, PierStr payload) -> uint32_t { return text(payload).size(); };
    h.bus_publish_vetoable = [](void*, PierStr, PierStr, uint32_t* n) {
        *n = 3;
        return true;
    };
    h.bus_subscriber_count = [](PierStr) -> uint32_t { return 5; };
    h.service_register = [](void*, PierStr s, PierServiceCb cb, void* user) -> uint64_t {
        if (!providers.emplace(text(s), Provider{cb, user}).second)
            return 0;
        services[++seq] = text(s);
        return seq;
    };
    h.service_unregister = [](void*, uint64_t id) {
        providers.erase(services.at(id));
        return services.erase(id) == 1;
    };
    h.service_list = [](void* ctx, PierStrSink sink) {
        sink(ctx, str(R"([{"name":"echo","mod":"mod","registration":8}])"));
    };
    h.service_call = [](void*, PierStr name, PierStr req, void* ctx, PierStrSink sink) {
        if (text(name) == "echo") {
            sink(ctx, req);
            return PIER_SERVICE_OK;
        }
        if (text(name) == "error") {
            sink(ctx, str("denied"));
            return PIER_SERVICE_ERROR;
        }
        return PIER_SERVICE_NOT_FOUND;
    };
    h.service_call_bound = [](void*, PierStr, PierStr mod, uint64_t id, PierStr req, void* ctx, PierStrSink sink) {
        if (text(mod) != "mod" || id != 8)
            return PIER_SERVICE_NOT_FOUND;
        sink(ctx, req);
        return PIER_SERVICE_OK;
    };
    h.service_caller = [](void* ctx, PierStrSink sink) { sink(ctx, str("rust-example")); };
    h.schedule_after_for = [](void*, PierTaskCb cb, void*, uint64_t, PierReleaseFn) -> uint64_t {
        task = cb;
        return 42;
    };
    h.schedule_cancel = [](void*, uint64_t id) {
        task = nullptr;
        return id == 42;
    };
    return h;
}
bool request(std::string name, std::string input, std::string& out) {
    auto provider = providers.at(name);
    return provider.cb(provider.user, str(name), str(input), &out, save);
}
} // namespace

namespace bridge::remote {
bool onServerThread() {
    return server;
}
bool expose(std::string const& name, Handler cb) {
    return methods.emplace(name, cb).second;
}
void remove(std::string const& name) {
    methods.erase(name);
}
bool exists(Target const& target) {
    return script && target.ns == "test";
}
Json call(Target const& t, Json const& args) {
    CHECK(server);
    if (!exists(t))
        throw std::runtime_error("missing export");
    lastArgs = args;
    return response;
}
} // namespace bridge::remote

int main() {
    auto api = host();
    PierModVTable mod{};
    api.layout++;
    CHECK(!pier_main_v3(&api, &api, &mod));
    CHECK(mod.layout == PIER_ABI_LAYOUT);
    api.layout--;
#ifdef PIER_BUILD_CLIENT
    constexpr uint32_t side = PIER_FLAG_CLIENT;
#else
    constexpr uint32_t side = 0;
#endif
    CHECK(mod.mod_flags == side);
    api.host_flags = side ^ PIER_FLAG_CLIENT;
    CHECK(!pier_main_v3(&api, &api, &mod));
    api.host_flags = side;
    CHECK(pier_main_v3(&api, &api, &mod));
    methods.emplace("subscribe", nullptr);
    CHECK(!mod.on_enable(nullptr));
    CHECK(methods.size() == 1 && methods.contains("subscribe") && providers.empty());
    methods.clear();
    CHECK(mod.on_enable(nullptr));
    CHECK(methods.size() == 11 && providers.size() == 1);
    CHECK(run("events")["value"] == Json::array({"PlayerChangeGameModeEvent"}));
    CHECK(run("events", {true})["value"].size() == 3);
    CHECK(run("listen", {"ChatEvent", "test", "on"})["ok"] == false);
    Json listen = {"PlayerChangeGameModeEvent", "test", "on", 4};
    auto id = run("listen", listen).at("value");
    CHECK(priority == 4 && id == run("listen", listen)["value"]);
    std::string out;
    response = false;
    eventCb(eventUser, str("id"), str("{to:1}"), &out, save);
    CHECK(out == "{cancelled:1b}" && lastArgs == Json::array({"{to:1}", "id"}));
    response = {{"snbt", "{action:'keep'}"}};
    eventCb(eventUser, str("id"), str("{}"), &out, save);
    CHECK(out == "{action:'keep'}");
    CHECK(run("unsubscribe", {id})["value"] == true && !eventCb);
    CHECK(run("unsubscribe", {id})["value"] == false);
    CHECK(run("subscribe", {"news", "missing", "on"})["ok"] == false);
    CHECK(run("subscribe", {"news", "test", "on"})["ok"] == true);
    response = false;
    CHECK(busCb(busUser, str("news"), str("hello")));
    CHECK(lastArgs == Json::array({"hello", "news"}));
    response = true;
    CHECK(!busCb(busUser, str("news"), str("ok")));
    CHECK(run("publish", {"news", std::string("a\0b", 3)})["value"] == 3);
    auto v = run("publishVetoable", {"news", ""})["value"];
    CHECK(v["delivered"] == 3 && v["vetoed"] == true);
    CHECK(run("subscriberCount", {"news"})["value"] == 5);
    CHECK(run("call", {"echo", ""})["value"] == "");
    CHECK(run("call", {"missing", ""})["code"] == 1);
    CHECK(run("call", {"error", ""})["error"] == "denied");
    auto endpoint = run("services")["value"][0];
    CHECK(run("callBound", {endpoint, "123"})["value"] == "123");
    endpoint["registration"] = 9;
    CHECK(run("callBound", {endpoint, "123"})["code"] == 1);
    CHECK(run("provide", {"js", "test", "svc"})["ok"] == true);
    response = {{"ok", true}, {"value", "{}"}};
    CHECK(request("js", "raw", out) && out == "{}");
    CHECK(lastArgs == Json::array({"raw", "rust-example", "js"}));
    response = {{"ok", false}, {"error", "declined"}};
    CHECK(!request("js", "", out) && out == "declined");
    response = Json::array({false, 1, "text"});
    CHECK(request("pier.lse.call", R"({"namespace":"test","function":"f","args":[1,{"key":true}]})", out));
    CHECK(Json::parse(out) == response && lastArgs[1]["key"] == true);
    CHECK(!request("pier.lse.call", "not JSON", out));
    CHECK(!request("pier.lse.call", R"({"namespace":"Pier","function":"call"})", out));
    server = false;
    CHECK(!request("js", "", out) && out.find("server thread") != std::string::npos);
    CHECK(!busCb(busUser, str("news"), str("")));
    server = true;
    script = false;
#ifdef PIER_BUILD_CLIENT
    CHECK(!task && stopCb);
    stopCb(nullptr, {}, {}, nullptr, nullptr);
#else
    CHECK(task != nullptr);
    task(nullptr);
#endif
    CHECK(!busCb && providers.size() == 1);
    script = true;
    CHECK(run("listen", listen)["ok"] == true);
    CHECK(mod.on_disable(nullptr) && !eventCb && !stopCb && !task && methods.empty() && services.empty());
    CHECK(mod.on_enable(nullptr) && mod.on_unload(nullptr) && methods.empty() && providers.empty());
    std::cout << checks << " checks passed\n";
}
