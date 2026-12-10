#!/usr/bin/env python3
"""Linux/macOS equivalent of tools/Build-Web.ps1.
Usage: build_web_linux.py <source-root> <wasi-sdk-dir> <out.html> [--wasm-only]
       [--package <firmware.fwsc> <build_id> --source-url <https url>]
Without --package it makes a local preview; with it, the all-in-one workbench
(flasher + simulator + sample writer), like Build.ps1 -Package."""
import base64, hashlib, html, json, os, re, subprocess, sys

root, wasi, out = sys.argv[1], sys.argv[2], sys.argv[3]
wasm_only = '--wasm-only' in sys.argv
package = source_url = None
if '--package' in sys.argv:
    i = sys.argv.index('--package'); package = (sys.argv[i + 1], sys.argv[i + 2])
    source_url = sys.argv[sys.argv.index('--source-url') + 1]
    assert source_url.startswith('https://') and '@' not in source_url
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
if not package:
    web = re.sub(r'<a\b[^>]*href="/\*FM1_SOURCE_URL\*/"[^>]*>(.*?)</a>', r'<span>\1 (local preview)</span>', web)
payload = 'null'
if package:
    sha = lambda b: hashlib.sha256(b).hexdigest()
    fw = open(package[0], 'rb').read()
    product = re.search(r'#define FM1_UPDATE_PRODUCT "(FM-1_8\d{6})"', open(os.path.join(root, 'app/version.h')).read()).group(1)
    stock = open(os.path.join(root, 'sdk/firmware/FM-1_015.fwsc'), 'rb').read()
    assert sha(stock) == 'db1642b2b6fa5c2cccb11ffd13878068bb28601678d3644049f99dc40e7edb8a'
    from collections import OrderedDict as O
    st = O([('schema', 1), ('kind', 'stock'), ('product', 'FM-1_015'), ('profile', 'M-VAVE Original V15'), ('family', 7),
            ('release_version', 'V15'), ('build_id', sha(stock)), ('sha256', sha(stock)), ('bytes', len(stock)),
            ('loader_sha256', 'ef1f2db89b011fa53e71df363f0122de0ea896618c53fb53e8da676322004541'),
            ('data', base64.b64encode(stock).decode())])
    pk = O([('schema', 1), ('product', product), ('profile', 'dx7'), ('family', 7), ('release_version', ver),
            ('build_id', package[1]), ('sha256', sha(fw)), ('bytes', len(fw)),
            ('loader_sha256', sha(open(os.path.join(root, 'sdk/tools/pack/ota.bin'), 'rb').read())),
            ('hardware_validated', False), ('data', base64.b64encode(fw).decode()), ('stock', st)])
    payload = json.dumps(pk, separators=(',', ':'))
rd = lambda p: open(os.path.join(root, p), encoding='utf-8').read()
notices = ['APP: GPLv3 with the FM1 SDK linking exception; no warranty. SDK and firmware resources have '
           'separate redistribution terms in THIRD_PARTY.md. Source: ' + (source_url or 'local preview')]
if package:
    notices.append('FM-1 V15 recovery firmware: https://www.m-vave.com/download (PC Firmware / FM-1 V15). Distributed by '
                   'M-VAVE under Apache-2.0. Retain applicable licenses and notices; components with separate licenses '
                   'retain their terms. See THIRD_PARTY.md.')
for f in ('THIRD_PARTY.md', 'LICENSE.md'):
    notices.append('\n===== %s =====\n' % f + rd(f))
rep = {
    '/*FM1_SOURCE_URL*/': html.escape(source_url or '', quote=True),
    '/*FM1_PAYLOAD*/': 'const FM1_PACKAGE = ' + payload + ';',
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
