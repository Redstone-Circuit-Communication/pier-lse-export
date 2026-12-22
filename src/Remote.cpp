#include "Remote.h"
#include <RemoteCallAPI.h>
#include <ll/api/service/Bedrock.h>
#include <mc/server/ServerInstance.h>
#include <cmath>
#include <thread>

namespace bridge::remote {
namespace {
using Value = RemoteCall::ValueType;
using Number = RemoteCall::NumberType;
constexpr char Namespace[] = "Pier";

// LSE always extracts a NumberType as double, even if its source was int64.
double number(double n) {
    if (!std::isfinite(n) || std::abs(n) > 9007199254740991.0)
        throw std::invalid_argument("unsafe number; send 64-bit IDs as strings");
    return n;
}

Json unpack(Value const& arg, unsigned depth = 0) {
    if (depth > 64)
        throw std::invalid_argument("RemoteCall nesting exceeds 64");
    if (auto v = std::get_if<RemoteCall::Value>(&arg.value)) {
        if (auto b = std::get_if<bool>(v))
            return *b;
        if (auto s = std::get_if<std::string>(v))
            return *s;
        if (auto n = std::get_if<Number>(v))
            return number(n->f);
        if (std::holds_alternative<std::nullptr_t>(*v))
            return nullptr;
        throw std::invalid_argument("native MC objects are not JSON values");
    }
    if (auto list = std::get_if<Value::ArrayType>(&arg.value)) {
        auto out = Json::array();
        for (auto const& item : *list)
            out.push_back(unpack(item, depth + 1));
        return out;
    }
    auto out = Json::object();
    for (auto const& [k, v] : std::get<Value::ObjectType>(arg.value))
        out[k] = unpack(v, depth + 1);
    return out;
}

Value pack(Json const& v, unsigned depth = 0) {
    if (depth > 64)
        throw std::invalid_argument("JSON nesting exceeds 64");
    if (v.is_null())
        return nullptr;
    if (v.is_boolean())
        return v.get<bool>();
    if (v.is_number())
        return Number(number(v.get<double>()));
    if (v.is_string())
        return v.get<std::string>();
    if (v.is_array()) {
        Value::ArrayType items;
        items.reserve(v.size());
        for (auto const& item : v)
            items.emplace_back(pack(item, depth + 1));
        return items;
    }
    Value::ObjectType obj;
    for (auto const& [k, item] : v.items())
        obj.emplace(k, pack(item, depth + 1));
    return obj;
}
} // namespace

bool onServerThread() {
    auto server = ll::service::getServerInstance();
    return server && std::this_thread::get_id() == server->mServerInstanceThread->get_id();
}

bool expose(std::string const& name, Handler handler) {
    return RemoteCall::exportFunc(Namespace, name, [name, handler](Value::ArrayType args) noexcept -> Value {
        try {
            auto input = Json::array();
            for (auto const& arg : args)
                input.push_back(unpack(arg));
            return pack(handler(name, input));
        } catch (std::exception const& e) {
            try {
                return pack({{"ok", false}, {"error", e.what()}});
            } catch (...) {
            }
        } catch (...) {
        }
        return nullptr;
    });
}

void remove(std::string const& name) {
    RemoteCall::removeFunc(Namespace, name);
}

bool exists(Target const& target) {
    return RemoteCall::hasFunc(target.ns, target.name);
}

Json call(Target const& target, Json const& args) {
    // Resolve anew on each invocation: LSE removes its exports on script unload.
    auto fn = RemoteCall::importFunc(target.ns, target.name);
    if (!fn)
        throw std::runtime_error("missing export: " + target.ns + "::" + target.name);
    Value::ArrayType input;
    input.reserve(args.size());
    for (auto const& arg : args)
        input.emplace_back(pack(arg));
    return unpack(fn(std::move(input)));
}
} // namespace bridge::remote
