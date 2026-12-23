"""Run the unmodified demo in QuickJS-NG, with only server globals mocked."""
from pathlib import Path
import re
import quickjs

root = Path(__file__).resolve().parents[1]
server = '''
const callbacks = {}, calls = [], errors = [], lines = [];
const starters = [];
function start() { for (const cb of starters) cb(); }
let enabled = false;
function check(ok, message) { if (!ok) throw Error(message); }
const logger = {info: s => lines.push(s), error: s => errors.push(s)};
const mc = {listen(event, cb) {
    check(event === 'onServerStarted', event);
    starters.push(cb);
    return true;
}};
const NBT = {parseSNBT: value => value === 'bad' ? undefined : {toObject: () => ({from: 0, to: 1})}};
const methods = ['events', 'listen', 'unsubscribe', 'subscribe', 'publish', 'publishVetoable',
                 'subscriberCount', 'services', 'call', 'callBound', 'provide'];
const ll = {
    exports(fn, space, name) {
        check(space && typeof fn === 'function', name);
        callbacks[name] = fn;
        return true;
    },
    hasExported: (space, name) => enabled && space === 'Pier' && methods.includes(name),
    imports(space, name) {
        check(space === 'Pier' && methods.includes(name), space + '::' + name);
        return (...args) => {
            calls.push([name, ...args]);
            if (name === 'events') return {ok: true, value: ['PlayerChangeGameModeEvent']};
            if (name === 'services') return {ok: true, value: [{name: 'demo.echo'}]};
            if (name === 'publishVetoable') return {ok: true, value: {delivered: 1, vetoed: false}};
            if (name === 'call' || name === 'callBound') return {ok: true, value: args[1]};
            return {ok: true, value: 1};
        };
    }
};
'''
ctx = quickjs.Context()
ctx.eval(server)
ctx.eval((root / 'examples/PierLseDemo/main.js').read_text(encoding='utf-8'))
ctx.eval('''
start();
check(errors.length === 1 && !calls.length, 'missing bridge');
enabled = true;
start();
check(JSON.stringify(calls) === JSON.stringify([
    ['events'], ['listen','PlayerChangeGameModeEvent','PierLseDemo','onMode'],
    ['subscribe','demo.reply','PierLseDemo','onReply'], ['provide','demo.greet','PierLseDemo','greet'],
    ['services'], ['call','demo.echo','hello from QuickJS'], ['publish','demo.ready','QuickJS']
]), JSON.stringify(calls));
check(callbacks.onMode('bad','mode') && errors.length === 2, 'malformed SNBT');
check(callbacks.onMode('{from:0,to:1}','mode') && lines.includes('mode: 0 -> 1'), 'mode');
check(callbacks.onReply('reply','topic') && lines.includes('topic: reply'), 'topic');
const result = callbacks.greet('Alex','rust','demo.greet');
check(result.ok && result.value === 'Hello Alex from rust', 'provider');
check(callbacks.add(2,3) === 5, 'direct call');
''')
print('QuickJS demo passed (mocked server APIs)')

# Each guide builds on earlier snippets from the same page, not other pages.
count = 0
for page in [root / 'README.md', root / 'README.zh.md', *sorted((root / 'docs').glob('*/*.md'))]:
    blocks = re.findall(r'^```js(?: [^\n]*)?\n(.*?)^```$', page.read_text(encoding='utf-8'), re.M | re.S)
    if not blocks:
        continue
    ctx = quickjs.Context()
    ctx.eval(server + 'enabled = true;')
    try:
        ctx.eval('\n'.join(blocks))
        ctx.eval("start(); check(!errors.length && calls.length, 'no successful startup: ' + errors)")
        if page.name == 'lse.md':
            ctx.eval("""
                check(callbacks.mode('bad', 'mode') === true, 'invalid SNBT');
                check(callbacks.greet('Alex', 'rust').ok, 'provider');
                check(callbacks.changed('apple', 'shop.changed'), 'broadcast');
            """)
    except quickjs.JSException as error:
        raise SystemExit(f'{page}: {error}') from error
    count += len(blocks)
print(f'{count} JavaScript snippets passed (mocked server APIs)')
