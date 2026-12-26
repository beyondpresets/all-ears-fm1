#!/usr/bin/env python3
"""Build the GitHub Pages site (docs/) from echo/site: every page shares
site.css, the navigation, the display options and the footer.
  landing.template.html + ludwig_voice.wasm -> docs/index.html
  play.template.html    + echo.wasm         -> docs/play/index.html
  install.template.html                     -> docs/install/index.html
(docs/install/flasher.html is the official FM1 Open installer, made by the build.)"""
import base64, json, os, shutil
ECHO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOCS = os.path.join(os.path.dirname(ECHO), 'docs')
voice = base64.b64encode(open(os.path.join(ECHO, 'prototype', 'ludwig_voice.wasm'), 'rb').read()).decode()
phrases = {}
for line in open(os.path.join(ECHO, 'data', 'phrases.txt'), encoding='utf-8'):
    if line.startswith('SITE_'):
        k, v = line.strip().split('|', 1)
        phrases[k] = v
intro = [phrases[k] for k in sorted(phrases)]
def hero():
    """The FM-1 drawn as an SVG: yellow screen with Listen, knobs, 14 buttons, 27 keys,
    and a wave of light that runs out from middle C (CSS animation, twice, off for reduced motion)."""
    o = ['<svg class="device" viewBox="0 0 640 300" role="img" aria-labelledby="hero-t">',
         '<title id="hero-t">Drawing of the M-VAVE FM-1 running All Ears. Its yellow screen shows Listen, and a wave of light runs across the buttons and keys from middle C.</title>',
         '<rect x="12" y="12" width="616" height="276" rx="30" fill="#161616" stroke="#4a4a4a" stroke-width="3"/>',
         '<rect x="44" y="36" width="120" height="120" rx="8" fill="#2f2d28" stroke="#3a3a3a" stroke-width="3"/><rect x="49" y="41" width="110" height="110" rx="10" fill="#fcd757"/>',
         '<circle cx="104" cy="77" r="24" fill="#2f2d28"/><g fill="#fcd757"><path d="M91 72h6l7-6v22l-7-6h-6z"/></g><g fill="none" stroke="#fcd757" stroke-width="2.4" stroke-linecap="round"><path d="M109 71q4 6 0 12"/><path d="M114 67q8 10 0 20"/></g>',
         '<text x="104" y="124" text-anchor="middle" fill="#2f2d28" font-family="Asimovian,Verdana,sans-serif" font-size="20">Listen</text>',
         '<text x="104" y="141" text-anchor="middle" fill="#2f2d28" font-family="Hanken Grotesk,Verdana,sans-serif" font-size="9.5" font-weight="700">Round 1  Notes 3</text>']
    for i, x in enumerate([250, 310, 370, 430]):
        o.append(f'<circle cx="{x}" cy="72" r="19" fill="#262626" stroke="#555" stroke-width="2"/><path d="M{x} 72l{[-9,6,10,-4][i]} {[-11,-12,4,-13][i]}" stroke="#ddd" stroke-width="3" stroke-linecap="round"/>')
    o.append('<circle cx="560" cy="80" r="30" fill="#262626" stroke="#555" stroke-width="2"/><path d="M560 80l14-20" stroke="#ddd" stroke-width="3.5" stroke-linecap="round"/>')
    keys_x0, white_w, ky, kh = 44, 34.5, 182, 92
    origin_x = keys_x0 + 4 * white_w + white_w / 2          # middle C, the 5th white key from F3
    def delay(x): return abs(x - origin_x) / white_w * 0.07
    for i in range(14):
        x = 230 + i * 27
        o.append(f'<rect x="{x}" y="124" width="20" height="13" rx="3" fill="#2a2a2a" stroke="#555" stroke-width="1.5"/>')
        o.append(f'<rect class="glow" style="animation-delay:{delay(x + 10) + 0.15:.2f}s" x="{x}" y="124" width="20" height="13" rx="3" fill="#fff"/>')
    names = 'F G A B C D E F G A B C D E F G'.split()
    for i in range(16):
        x = keys_x0 + i * white_w
        o.append(f'<rect x="{x:.1f}" y="{ky}" width="{white_w - 2:.1f}" height="{kh}" rx="4" fill="#eee"/>')
        o.append(f'<rect class="glow" style="animation-delay:{delay(x + white_w / 2):.2f}s" x="{x:.1f}" y="{ky}" width="{white_w - 2:.1f}" height="{kh}" rx="4" fill="#eefc57"/>')
    # black keys after F, G, A, C, D (pattern from F)
    for i in range(15):
        if names[i] in ('F', 'G', 'A', 'C', 'D'):
            x = keys_x0 + (i + 1) * white_w - 11
            o.append(f'<rect x="{x:.1f}" y="{ky}" width="20" height="56" rx="3" fill="#111"/>')
            o.append(f'<rect class="glow" style="animation-delay:{delay(x + 10):.2f}s" x="{x:.1f}" y="{ky}" width="20" height="56" rx="3" fill="#b9c63c"/>')
    o.append(f'<circle class="still" cx="{origin_x:.1f}" cy="{ky + kh - 14}" r="7" fill="#eefc57" opacity="0"/>')
    o.append('</svg>')
    return ''.join(o)


SITE = os.path.join(ECHO, 'site')
def part(name): return open(os.path.join(SITE, name), encoding='utf-8').read()
CSS, HEAD, OPTS, PREFS, NAV, FOOT = (part(n) for n in ('site.css', 'prefs_head.html', 'display_options.html', 'prefs.js', 'nav.html', 'footer.html'))
game_wasm = base64.b64encode(open(os.path.join(ECHO, 'prototype', 'echo.wasm'), 'rb').read()).decode()


def page(template, current, root, extra):
    t = part(template)
    nav = NAV
    for name in ('home', 'play', 'install'):
        nav = nav.replace('%%C_' + name + '%%', ' aria-current="page"' if name == current else '')
    t = (t.replace('%%NAV%%', nav).replace('%%FOOTER%%', FOOT).replace('%%DISPLAY_OPTIONS%%', OPTS)
          .replace('%%PREFS_HEAD%%', HEAD).replace('%%CSS%%', CSS).replace('%%PREFS_JS%%', PREFS)
          .replace('%%R%%', root))
    for key, value in extra.items():
        t = t.replace(key, value)
    assert '%%' not in t, template + ': unfilled placeholder'
    return t


def write(rel, text):
    path = os.path.join(DOCS, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8').write(text)


write('index.html', page('landing.template.html', 'home', '', {'%%HERO%%': hero(), '%%VOICE_WASM%%': voice, '%%INTRO%%': json.dumps(intro)}))
write('play/index.html', page('play.template.html', 'play', '../', {'%%WASM%%': game_wasm}))
write('install/index.html', page('install.template.html', 'install', '../', {}))
shots = os.path.join(DOCS, 'assets', 'screens')
os.makedirs(shots, exist_ok=True)
for name in os.listdir(os.path.join(SITE, 'screens')):
    if name.endswith('.png'):
        shutil.copyfile(os.path.join(SITE, 'screens', name), os.path.join(shots, name))
print('docs/index.html, docs/play/index.html and docs/install/index.html written')
