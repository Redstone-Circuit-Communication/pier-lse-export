// Load alongside LiteLDev/legacy-script-engine-api. No runtime import is needed.
declare namespace PierLse {
    type Result<T> = { ok: true; value: T } | { ok: false; error: string; code?: 1 | 2 | 3 };
    type Ticket = number;
    type Endpoint = { name: string; mod: string; registration: number };
    type EventHandler = (snbt: string, eventId: string) => boolean | { snbt: string };
    type BusHandler = (payload: string, topic: string) => boolean;
    type Provider = (request: string, callerMod: string, name: string) => Result<string>;
    interface Api {
        events(all?: boolean): Result<string[]>;
        listen(id: string, ns: string, fn: string, priority?: 0 | 1 | 2 | 3 | 4): Result<Ticket>;
        unsubscribe(ticket: Ticket): Result<boolean>;
        subscribe(topic: string, ns: string, fn: string): Result<Ticket>;
        publish(topic: string, payload: string): Result<number>;
        publishVetoable(topic: string, payload: string): Result<{ delivered: number; vetoed: boolean }>;
        subscriberCount(topic: string): Result<number>;
        services(): Result<Endpoint[]>;
        call(name: string, request: string): Result<string>;
        callBound(endpoint: Endpoint, request: string): Result<string>;
        provide(name: string, ns: string, fn: string): Result<Ticket>;
    }
}

declare namespace ll {
    function imports<K extends keyof PierLse.Api>(namespace: "Pier", name: K): PierLse.Api[K];
}
