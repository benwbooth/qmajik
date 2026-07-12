import sys, json
sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

S='/tmp/ben/claude-1000/-home-ben-src-qmajik/fd34cb85-0820-4100-8dcc-eab2b7c8cb44/scratchpad'
out = {}
for sel in range(21):
    g = load_snapshot(f'{S}/boot_1234.snap')
    g.audio_log = []
    ok = True
    try:
        g.call_far(0x37499, [sel], cs=0x3625, max_insns=20_000_000)
    except Exception as e:
        ok = False
    out[sel] = {'complete': ok, 'events': [list(e) for e in g.audio_log]}
    n = len(g.audio_log)
    print(f'sel {sel}: {n} events{"" if ok else " (CAPPED)"}')
    for e in g.audio_log[:10]:
        print('   ', e)
    if n > 10:
        print('    ...')
json.dump(out, open('/tmp/orig_audio_selectors.json', 'w'))
