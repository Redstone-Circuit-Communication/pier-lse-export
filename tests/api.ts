// Compile-only: a regression to HelpLib's generic `any` must fail this check.
const listenMode = ll.imports("Pier", "listen");
const ticket: PierLse.Result<number> = listenMode("PlayerChangeGameModeEvent", "Test", "mode", 2);
if (ticket.ok) ll.imports("Pier", "unsubscribe")(ticket.value);
// @ts-expect-error Pier priorities run from 0 through 4
listenMode("PlayerChangeGameModeEvent", "Test", "mode", 5);
// @ts-expect-error bus payloads must be strings
ll.imports("Pier", "publish")("test", { score: 7 });
// @ts-expect-error callbacks are exported names, not function values
ll.imports("Pier", "subscribe")("test", "Test", () => true);
