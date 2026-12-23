const ns = "PierLseDemo";

/** @template T @param {PierLse.Result<T>} result @returns {T} */
function unwrap(result) {
    if (!result || !result.ok) throw new Error(result ? result.error : "Missing bridge response");
    return result.value;
}

/** @param {string} name @param {(...args: any[]) => any} callback */
function expose(name, callback) {
    if (!ll.exports(callback, ns, name)) throw new Error("Duplicate export: " + name);
}

/** @type {PierLse.EventHandler} */
const onMode = (snbt, id) => {
    const tag = NBT.parseSNBT(snbt);
    if (!tag) {
        logger.error(`Invalid SNBT for ${id}`);
        return true;
    }
    const data = tag.toObject();
    logger.info(`${id}: ${data.from} -> ${data.to}`);
    return true; // Return false to block the game mode change.
};
/** @type {PierLse.BusHandler} */
const onReply = (payload, topic) => {
    logger.info(`${topic}: ${payload}`);
    return true;
};
/** @type {PierLse.Provider} */
const greet = (request, caller) => ({ok: true, value: `Hello ${request} from ${caller}`});
/** @param {number} a @param {number} b */
function add(a, b) { return a + b; }

expose("onMode", onMode);
expose("onReply", onReply);
expose("greet", greet);
expose("add", add);

mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "events")) {
        logger.error("pier-lse-export is not enabled");
        return;
    }
    const events = unwrap(ll.imports("Pier", "events")());
    logger.info(`Pier: ${events.length} extra events`);
    if (events.includes("PlayerChangeGameModeEvent")) {
        unwrap(ll.imports("Pier", "listen")("PlayerChangeGameModeEvent", ns, "onMode"));
    }
    unwrap(ll.imports("Pier", "subscribe")("demo.reply", ns, "onReply"));
    unwrap(ll.imports("Pier", "provide")("demo.greet", ns, "greet"));
    if (unwrap(ll.imports("Pier", "services")()).some(s => s.name === "demo.echo")) {
        logger.info(unwrap(ll.imports("Pier", "call")("demo.echo", "hello from QuickJS")));
        unwrap(ll.imports("Pier", "publish")("demo.ready", "QuickJS"));
    }
});
