#include "Remote.h"
#include "Events.h"
#include <sdk/abi.h>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>

namespace bridge {
namespace {
using namespace std::literals;
#ifdef PIER_BUILD_CLIENT
constexpr uint32_t sideFlag = PIER_FLAG_CLIENT;
#else
constexpr uint32_t sideFlag = 0;
#endif
constexpr auto gateway = "pier.lse.call"sv;
const std::array<std::string, 11> exports{"events",  "listen",          "unsubscribe",     "subscribe",
                                          "publish", "publishVetoable", "subscriberCount", "services",
                                          "call",    "callBound",       "provide"};
PierApi const* api;
PierModHandle self;
size_t exported = 0;
uint64_t gatewayId = 0;
#ifdef PIER_BUILD_CLIENT
PierListenerHandle worldStop{};
std::chrono::steady_clock::time_point nextPrune{};
#else
uint64_t cleanupTask = 0;
#endif
unsigned active = 0;

enum class Kind { Event, Bus, Service };
struct Binding {
    Kind kind;
    std::string key;
    Target target;
    int priority;
    PierListenerHandle listener{};
    uint64_t registration{};
};
// Opaque, never reused during this DLL lifetime. A worker may already have
// copied a host subscription when the server thread removes the binding.
std::map<uint32_t, Binding> bindings;
uint32_t nextId = 1;

PierStr str(std::string_view s) {
    return {s.data(), s.size()};
}
std::string copy(PierStr s) {
    return s.len ? std::string(s.ptr, s.len) : std::string{};
}
void log(std::string_view message) {
    api->log(self, 1, str(message));
}

struct Scope {
    Scope() {
        if (!remote::onServerThread())
            throw std::runtime_error("Pier/LSE requires the server thread");
        if (active >= 16)
            throw std::runtime_error("Pier/LSE recursion limit");
        ++active;
    }
    ~Scope() { --active; }
};

// Never propagate an allocation exception through a Pier sink.
template <class T> struct Output {
    T data{};
    bool failed = false;
    static void receive(void* ctx, PierStr v) noexcept {
        auto& out = *static_cast<Output*>(ctx);
        try {
            if constexpr (std::is_same_v<T, std::string>)
                out.data = copy(v);
            else
                out.data.insert(copy(v));
        } catch (...) {
            out.failed = true;
        }
    }
    T take() {
        if (failed)
            throw std::runtime_error("could not collect Pier output");
        return std::move(data);
    }
};
using Text = Output<std::string>;

std::set<std::string> events() {
    Output<std::set<std::string>> out;
    if (!api->list_events_checked(&out, out.receive))
        throw std::runtime_error("event enumeration failed");
    return out.take();
}

std::string const& text(Json const& v, bool empty = false) {
    if (!v.is_string() || (!empty && v.get_ref<std::string const&>().empty()))
        throw std::invalid_argument(empty ? "expected a string" : "expected a nonempty string");
    return v.get_ref<std::string const&>();
}
uint64_t integer(Json const& v, uint64_t max) {
    if (v.is_number()) {
        auto n = v.get<double>();
        if (n >= 0 && n <= max && std::trunc(n) == n)
            return static_cast<uint64_t>(n);
    }
    throw std::invalid_argument("integer out of range");
}
Target endpoint(Json const& ns, Json const& name) {
    Target t{text(ns), text(name)};
    if (t.ns == "Pier" || t.ns.find("::") != std::string::npos)
        throw std::invalid_argument("reserved or invalid RemoteCall namespace");
    return t;
}

bool drop(uint32_t id) {
    auto it = bindings.find(id);
    if (it == bindings.end())
        return false;
    auto& b = it->second;
    bool ok = false;
    switch (b.kind) {
    case Kind::Event:
        ok = api->unsubscribe_event(self, b.listener);
        break;
    case Kind::Bus:
        ok = api->bus_unsubscribe(self, b.registration);
        break;
    case Kind::Service:
        ok = api->service_unregister(self, b.registration);
        break;
    }
    bindings.erase(it);
    return ok;
}
void prune() {
    for (auto it = bindings.begin(); it != bindings.end();) {
        auto entry = it++;
        if (!remote::exists(entry->second.target))
            drop(entry->first);
    }
}
#ifdef PIER_BUILD_CLIENT
// Pier schedules client tasks on the render side, but LSE belongs to the local server.
// Clear the old world's tickets before another world can reuse the same export names.
void endWorld(void*, PierStr, PierStr, void*, PierStrSink) noexcept {
    try {
        Scope scope;
        while (!bindings.empty())
            drop(bindings.begin()->first);
    } catch (...) {
        log("failed to clear LSE world bindings");
    }
}
#else
void scheduleCleanup();
void cleanup(void*) noexcept {
    cleanupTask = 0;
    try {
        Scope scope;
        prune();
    } catch (...) {
        log("failed to prune LSE callbacks");
    }
    scheduleCleanup();
}
void scheduleCleanup() {
    if (!cleanupTask && !bindings.empty()) {
        cleanupTask = api->schedule_after_for(self, cleanup, nullptr, 5000, nullptr);
        if (!cleanupTask)
            log("could not schedule LSE callback cleanup");
    }
}
#endif
Target resolve(void* user) {
    auto id = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(user));
    auto it = bindings.find(id);
    if (it == bindings.end())
        throw std::runtime_error("stale LSE binding");
    return it->second.target; // callback can unsubscribe itself
}
void onEvent(void* user, PierStr id, PierStr snbt, void* ctx, PierStrSink write) noexcept {
    try {
        Scope scope;
        auto result = remote::call(resolve(user), Json::array({copy(snbt), copy(id)}));
        if (!write)
            return;
        if (result == false)
            write(ctx, str("{cancelled:1b}"));
        else if (result.is_object() && result.contains("snbt"))
            write(ctx, str(text(result.at("snbt"))));
    } catch (std::exception const& e) {
        log(e.what());
    } catch (...) {
        log("LSE event callback failed");
    }
}
bool onBus(void* user, PierStr topic, PierStr payload) noexcept {
    try {
        Scope scope;
        // LSE false means cancel, Pier true means veto.
        return remote::call(resolve(user), Json::array({copy(payload), copy(topic)})) == false;
    } catch (std::exception const& e) {
        log(e.what());
    } catch (...) {
        log("LSE bus callback failed");
    }
    return false;
}

// JSON is used only by the generic gateway. Native Pier services and topics
// carry opaque UTF-8, including empty strings and strings that look like JSON.
std::string invoke(PierStr request) {
    auto data = Json::parse(copy(request), [](int depth, Json::parse_event_t, Json&) {
        if (depth > 64)
            throw std::invalid_argument("request nesting exceeds 64");
        return true;
    });
    auto target = endpoint(data.at("namespace"), data.at("function"));
    auto args = data.value("args", Json::array());
    if (!args.is_array())
        throw std::invalid_argument("args must be an array");
    return remote::call(target, args).dump();
}
bool onService(void* user, PierStr name, PierStr request, void* ctx, PierStrSink reply) noexcept {
    if (!reply)
        return false;
    try {
        Scope scope;
        if (!user) {
            auto value = invoke(request);
            reply(ctx, str(value));
            return true;
        }
        Text caller;
        api->service_caller(&caller, Text::receive);
        auto result = remote::call(resolve(user), Json::array({copy(request), caller.take(), copy(name)}));
        auto ok = result.at("ok").get<bool>();
        reply(ctx, str(text(result.at(ok ? "value" : "error"), true)));
        return ok;
    } catch (std::exception const& e) {
        reply(ctx, str(e.what()));
    } catch (...) {
        reply(ctx, str("LSE service callback failed"));
    }
    return false;
}

uint32_t bind(Kind kind, std::string const& key, Target target, int priority) {
    if (!remote::exists(target))
        throw std::invalid_argument("export the callback with ll.exports first");
    for (auto const& [id, b] : bindings) {
        if (b.kind == kind && b.key == key && b.target == target) {
            if (b.priority != priority)
                throw std::invalid_argument("unsubscribe before changing priority");
            return id;
        }
    }
#ifdef PIER_BUILD_CLIENT
    if (!worldStop) {
        worldStop = api->subscribe_event(self, str("ll::event::ServerStoppingEvent"), 4, endWorld, nullptr);
        if (!worldStop)
            throw std::runtime_error("cannot track local world shutdown");
    }
#endif
    if (!nextId)
        throw std::runtime_error("binding IDs exhausted");
    auto id = nextId++;
    auto user = reinterpret_cast<void*>(static_cast<uintptr_t>(id));
    auto& b = bindings.emplace(id, Binding{kind, key, std::move(target), priority}).first->second;
    switch (kind) {
    case Kind::Event:
        b.listener = api->subscribe_event(self, str(key), priority, onEvent, user);
        break;
    case Kind::Bus:
        b.registration = api->bus_subscribe(self, str(key), onBus, user);
        break;
    case Kind::Service:
        b.registration = api->service_register(self, str(key), onService, user);
        break;
    }
    if (!b.listener && !b.registration) {
        bindings.erase(id);
        throw std::runtime_error("Pier rejected registration: " + key);
    }
#ifndef PIER_BUILD_CLIENT
    scheduleCleanup();
#endif
    return id;
}
Json run(std::string const& op, Json const& a) {
    auto count = [&](size_t min, size_t max) {
        if (a.size() < min || a.size() > max)
            throw std::invalid_argument("wrong argument count: " + op);
    };
    if (op == "events") {
        count(0, 1);
        bool all = !a.empty() && a[0].get<bool>();
        auto ids = events();
        if (!all)
            std::erase_if(ids, [](auto const& id) { return !extraEvent(id); });
        return ids;
    }
    if (op == "services") {
        count(0, 0);
        Text out;
        api->service_list(&out, Text::receive);
        return Json::parse(out.take());
    }
    if (op == "unsubscribe") {
        count(1, 1);
        return drop(static_cast<uint32_t>(integer(a[0], UINT32_MAX)));
    }
    if (op == "listen") {
        count(3, 4);
        auto const& id = text(a[0]);
        if (!events().contains(id))
            throw std::invalid_argument("use an exact ID from events(true)");
        int priority = a.size() == 4 ? static_cast<int>(integer(a[3], 4)) : 2;
        return bind(Kind::Event, id, endpoint(a[1], a[2]), priority);
    }
    auto const& key = text(a.at(0));
    if (key.size() > 128)
        throw std::invalid_argument("topic or service name exceeds 128 bytes");
    if (op == "subscribe" || op == "provide") {
        count(3, 3);
        return bind(op == "subscribe" ? Kind::Bus : Kind::Service, key, endpoint(a[1], a[2]), 0);
    }
    if (op == "subscriberCount") {
        count(1, 1);
        return api->bus_subscriber_count(str(key));
    }
    if (op == "publish" || op == "publishVetoable") {
        count(2, 2);
        auto payload = str(text(a[1], true));
        if (op == "publish")
            return api->bus_publish(self, str(key), payload);
        uint32_t delivered = 0;
        bool vetoed = api->bus_publish_vetoable(self, str(key), payload, &delivered);
        return {{"delivered", delivered}, {"vetoed", vetoed}};
    }
    throw std::invalid_argument("unknown operation");
}

Json dispatch(std::string const& op, Json const& args) {
    try {
        Scope scope;
#ifdef PIER_BUILD_CLIENT
        auto now = std::chrono::steady_clock::now();
        if (active == 1 && now >= nextPrune) {
            nextPrune = now + std::chrono::seconds(5);
            prune();
        }
#endif
        if (op == "call" || op == "callBound") {
            if (args.size() != 2)
                throw std::invalid_argument("expected service and request");
            Text out;
            auto request = str(text(args[1], true));
            auto const& svc = args[0];
            auto code = op == "call"
                            ? api->service_call(self, str(text(svc)), request, &out, Text::receive)
                            : api->service_call_bound(self, str(text(svc.at("name"))), str(text(svc.at("mod"))),
                                                      integer(svc.at("registration"), 9007199254740991ULL),
                                                      request, &out, Text::receive);
            if (code == PIER_SERVICE_OK)
                return {{"ok", true}, {"value", out.take()}};
            auto error = out.take();
            if (error.empty() && code != PIER_SERVICE_ERROR)
                error = code == PIER_SERVICE_NOT_FOUND ? "service not found"
                        : code == PIER_SERVICE_REFUSED ? "service refused"
                                                       : "provider error";
            return {{"ok", false}, {"code", code}, {"error", error}};
        }
        return {{"ok", true}, {"value", run(op, args)}};
    } catch (std::exception const& e) {
        return {{"ok", false}, {"error", e.what()}};
    } catch (...) {
        return {{"ok", false}, {"error", "Pier bridge failed"}};
    }
}

bool disable(void*) noexcept {
    if (active)
        return false; // never erase an executing RemoteCall callback
    try {
        while (exported) {
            remote::remove(exports[exported - 1]);
            --exported;
        }
#ifdef PIER_BUILD_CLIENT
        if (worldStop)
            api->unsubscribe_event(self, worldStop);
        worldStop = nullptr;
#else
        if (cleanupTask)
            api->schedule_cancel(self, cleanupTask);
        cleanupTask = 0;
#endif
        while (!bindings.empty())
            drop(bindings.begin()->first);
        if (gatewayId)
            api->service_unregister(self, gatewayId);
        gatewayId = 0;
        return true;
    } catch (...) {
        log("Pier/LSE cleanup failed");
        return false;
    }
}

bool enable(void*) noexcept {
    if (gatewayId)
        return true;
    try {
        gatewayId = api->service_register(self, str(gateway), onService, nullptr);
        if (!gatewayId)
            throw std::runtime_error("could not register pier.lse.call");
        for (auto const& name : exports) {
            if (!remote::expose(name, dispatch))
                throw std::runtime_error("RemoteCall collision: Pier::" + name);
            ++exported;
        }
        api->log(self, 3, str("Pier/LSE bridge enabled"));
        return true;
    } catch (std::exception const& e) {
        log(e.what());
    } catch (...) {
        log("Pier/LSE startup failed");
    }
    disable(nullptr);
    return false;
}
} // namespace
} // namespace bridge

PIER_MAIN_EXPORT bool pier_main_v3(PierApi const* host, PierModHandle mod, PierModVTable* out) {
    if (!host || !mod || !out)
        return false;
    *out = {sizeof(PierModVTable), PIER_ABI_VERSION, bridge::sideFlag, PIER_ABI_LAYOUT, nullptr, bridge::enable,
            bridge::disable,       bridge::disable};
    if (host->struct_size < sizeof(PierApi) || host->abi_version != PIER_ABI_VERSION ||
        host->layout != PIER_ABI_LAYOUT || (host->host_flags & PIER_FLAG_CLIENT) != bridge::sideFlag)
        return false;
    if (!host->log || !host->list_events_checked || !host->subscribe_event || !host->unsubscribe_event ||
        !host->bus_subscribe || !host->bus_unsubscribe || !host->bus_publish || !host->bus_publish_vetoable ||
        !host->bus_subscriber_count || !host->service_register || !host->service_unregister ||
        !host->service_call || !host->service_call_bound || !host->service_list || !host->service_caller ||
        !host->schedule_after_for || !host->schedule_cancel)
        return false;
    bridge::api = host;
    bridge::self = mod;
    return true;
}
