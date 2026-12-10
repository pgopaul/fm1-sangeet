#!/usr/bin/env python3
"""Linux/macOS equivalent of tools/Build-Web.ps1 -LocalPreview.
Usage: build_web.py <source-root> <wasi-sdk-dir> <out.html> [--wasm-only]"""
import base64, hashlib, html, json, os, re, subprocess, sys

root, wasi, out = sys.argv[1], sys.argv[2], sys.argv[3]
wasm_only = '--wasm-only' in sys.argv
names = []
for top in ('app', 'web', 'third_party/synth'):
    for d, _, files in os.walk(os.path.join(root, top)):
        for f in files:
            rel = os.path.relpath(os.path.join(d, f), root).replace('\\', '/')
            if rel.startswith('app/board/'):
                continue
            if rel.endswith('.c'):
                names.append(rel)
names.sort()
opts = ['--sysroot=' + os.path.join(wasi, 'share/wasi-sysroot'), '-std=c11', '-O2', '-fwrapv',
        '-fno-fast-math', '-ffp-contract=off', '-DFM1_HOST_TEST', '-DFM1_OPEN_WEB', '-Wall',
        '-Wextra', '-Werror', '-Wno-unused-function', '-Wno-array-parameter', '-mexec-model=reactor']
for inc in ('web/engine', 'web/synth', 'third_party/synth', 'sdk/include', 'app/synth', 'app'):
    opts.append('-I' + os.path.join(root, inc))
opts += [os.path.join(root, n) for n in names]
wasm = os.path.splitext(out)[0] + '.wasm'
opts += ['-Wl,--strip-all', '-Wl,-z,stack-size=131072', '-Wl,--initial-memory=4194304',
         '-Wl,--max-memory=33554432', '-o', wasm]
subprocess.run([os.path.join(wasi, 'bin/clang')] + opts, check=True)
if wasm_only:
    sys.exit(0)
data = open(wasm, 'rb').read()
ver = re.search(r'#define FM1_RELEASE_VERSION "(V\d+)"', open(os.path.join(root, 'app/version.h')).read()).group(1)
sim = json.dumps({'schema': 1, 'release_version': ver, 'sha256': hashlib.sha256(data).hexdigest(),
                  'source_sha256': '0' * 64, 'sample_bank': 'synthesized-demo',
                  'data': base64.b64encode(data).decode()}, separators=(',', ':'))
web = open(os.path.join(root, 'sdk/Update.html.in'), encoding='utf-8').read()
web = re.sub(r'<a\b[^>]*href="/\*FM1_SOURCE_URL\*/"[^>]*>(.*?)</a>', r'<span>\1 (local preview)</span>', web)
rd = lambda p: open(os.path.join(root, p), encoding='utf-8').read()
notices = ['APP: GPLv3 with the FM1 SDK linking exception; no warranty. SDK and firmware resources have '
           'separate redistribution terms in THIRD_PARTY.md. Source: local preview']
for f in ('THIRD_PARTY.md', 'LICENSE.md'):
    notices.append('\n===== %s =====\n' % f + rd(f))
rep = {
    '/*FM1_SOURCE_URL*/': '',
    '/*FM1_PAYLOAD*/': 'const FM1_PACKAGE = null;',
    '/*FM1_SIMULATOR*/': 'const FM1_SIMULATOR = ' + sim + ';',
    '/*FM1_I18N*/': rd('sdk/I18n.js'),
    '/*FM1_SCRIPT*/': rd('sdk/WebUpdate.js'),
    '/*FM1_SIM_SCRIPT*/': rd('sdk/Simulator.js'),
    '/*FM1_SAMPLE_SCRIPT*/': rd('sdk/Samples.js'),
    '/*FM1_NOTICES*/': html.escape('\n'.join(notices), quote=True),
}
for k, v in rep.items():
    web = web.replace(k, v)
left = re.findall(r'/\*FM1_[A-Z_]+\*/', web)
if left:
    sys.exit('Unexpanded placeholder: %s' % left)
open(out, 'w', encoding='utf-8').write(web)
print('wrote', out, len(web), 'bytes; wasm', len(data))
