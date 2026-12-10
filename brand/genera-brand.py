# FCP NASTRO · brand kit (10/12/2026), nello stile dei plugin FCP (BODY, DHRON, HUMAN, SHAPEZ, PRECISION, HOMER, SISSY):
# simbolo disegnato a sinistra, logotipo a tratto continuo arrotondato, riga di famiglia "FELICIANO CHIRIACO PLUGINS".
# NASTRO e' un registratore a bobine. Simbolo: due bobine affiancate (anello, tre finestre, mozzo) e il nastro che scende
# dalle bobine e passa sotto la testina. Nel logotipo la O e' una piccola bobina con mozzo e tre razze.
# Palette: Grafite (piastra), Ambra (luce dei VU), Rame (ossido del nastro), Crema (quadrante dei VU), Alluminio.
# uso (da VIXER): python3 -I brand/nastro/genera-brand.py
import math, os, sys; D = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(D)); from _kit import svg, icon, build, CREAM
GRAFITE, AMBRA, RAME, CREMA, ALU, MIST = '#16171B', '#F2A23A', '#C8693A', '#F1E6D2', '#C5C9CE', '#9A9FA5'
def GR(i='nsg', x1=10, y1=10, x2=190, y2=200):
    return (f'<linearGradient id="{i}" gradientUnits="userSpaceOnUse" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}"><stop offset="0" stop-color="{AMBRA}"/>'
            f'<stop offset="1" stop-color="{RAME}"/></linearGradient>')
def windows(cx, cy, r1, r2, w=34, rot=-90):  # tre finestre della bobina: settori ad anello con angoli arrotondati
    p = ''
    for k in range(3):
        a0 = math.radians(rot + k * 120 - w); a1 = math.radians(rot + k * 120 + w)
        P = lambda r, a: f'{cx + r * math.cos(a):.1f} {cy + r * math.sin(a):.1f}'
        p += f'M{P(r1, a0)}A{r1} {r1} 0 0 1 {P(r1, a1)}L{P(r2, a1)}A{r2} {r2} 0 0 0 {P(r2, a0)}Z'
    return p
def spokes(cx, cy, r0, r1, rot=-90):  # tre razze dal mozzo all'anello
    d = ''
    for k in range(3):
        a = math.radians(rot + k * 120)
        d += f'M{cx + r0 * math.cos(a):.1f} {cy + r0 * math.sin(a):.1f}L{cx + r1 * math.cos(a):.1f} {cy + r1 * math.sin(a):.1f}'
    return d
def reel(cx, cy, r, c, sw):  # anello, mozzo, tre razze (niente spicchi pieni: sembrerebbero il simbolo della radioattivita')
    return (f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="none" stroke="{c}" stroke-width="{sw}"/>'
            f'<circle cx="{cx}" cy="{cy}" r="{r * .30:.1f}" fill="none" stroke="{c}" stroke-width="{sw * .8:.1f}"/>'
            f'<path d="{spokes(cx, cy, r * .30, r)}" stroke="{c}" stroke-width="{sw * .8:.1f}" stroke-linecap="round"/>')
def sym(c, head=None):  # simbolo 200 x 210: due bobine, nastro sotto la testina
    head = head or c
    return (reel(50, 64, 44, c, 11) + reel(150, 64, 44, c, 11) +
            f'<path d="M14 72L60 178H140L186 72" fill="none" stroke="{c}" stroke-width="9" stroke-linecap="round" stroke-linejoin="round"/>'
            f'<rect x="80" y="166" width="40" height="30" rx="9" fill="{head}"/>')
def word(c, o=None):  # NASTRO, tratto 24, altezza 12..148; la O e' una bobina
    o = o or c
    S = 'M98 30C88 18 72 12 56 12C30 12 14 26 14 46C14 92 104 70 104 112C104 134 86 148 58 148C38 148 20 140 10 126'
    return (f'<g fill="none" stroke="{c}" stroke-width="24" stroke-linecap="round" stroke-linejoin="round">'
            '<path d="M14 148V12L94 148V12"/><path d="M124 148L164 12L204 148M138 102H190"/>'
            f'<path d="{S}" transform="translate(222 0)"/><path d="M352 12H432M392 12V148"/>'
            '<path d="M462 148V12H500A34 34 0 0 1 500 80H462M494 80L532 148"/></g>'
            f'<circle cx="626" cy="80" r="68" fill="none" stroke="{o}" stroke-width="24"/><circle cx="626" cy="80" r="15" fill="none" stroke="{o}" stroke-width="12"/>'
            f'<path d="{spokes(626, 80, 15, 60)}" stroke="{o}" stroke-width="12" stroke-linecap="round"/>')
FAM = '<text x="14" y="200" fill="{c}" font-family="Raleway, Inter, Helvetica, Arial, sans-serif" font-weight="700" font-size="18" letter-spacing="5">FELICIANO CHIRIACO PLUGINS</text>'
def logo(c, w, o, fam, bg=None):
    return svg(1000, 250, f'<g transform="translate(24 22)">{sym(c)}</g><g transform="translate(270 30)">{word(w, o)}{FAM.format(c=fam)}</g>', bg, GR())
def panel(w, o):  # titolo del pannello: simbolo + scritta, senza riga di famiglia
    return svg(950, 210, f'<g>{sym("url(#nsgP)")}</g><g transform="translate(232 26)">{word(w, o)}</g>', None, GR('nsgP'))
ICO = (f'<linearGradient id="ib" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#2A2C31"/><stop offset="1" stop-color="{GRAFITE}"/></linearGradient>')
files = {
 'nastro-logo-dark.svg': logo('url(#nsg)', CREMA, AMBRA, MIST, GRAFITE), 'nastro-logo-light.svg': logo('url(#nsg)', GRAFITE, RAME, '#6B6F75', CREAM),
 'nastro-logo-mono-light.svg': logo(CREAM, CREAM, CREAM, CREAM), 'nastro-logo-mono-dark.svg': logo(GRAFITE, GRAFITE, GRAFITE, GRAFITE),
 'nastro-symbol.svg': svg(200, 210, sym('url(#nsg)'), None, GR()),
 'nastro-logo-panel.svg': panel(CREMA, AMBRA),            # su fondo scuro (piastra)
 'nastro-logo-panel-engraved.svg': panel(GRAFITE, RAME),  # inciso sull'alluminio
 'nastro-icon.svg': icon('url(#ib)', f'<g transform="translate(222 205) scale(2.9)">{sym("url(#nsgI)", AMBRA)}</g>', ICO + GR('nsgI')),
}
build(D, 'nastro', 'FCP NASTRO', files, [('Grafite', GRAFITE, 'piastra delle bobine, fondo scuro'), ('Ambra', AMBRA, 'luce dei VU, LED, accento'),
  ('Rame', RAME, 'ossido del nastro, fine della sfumatura'), ('Crema', CREMA, 'quadranti dei VU, scritte su scuro'),
  ('Alluminio', ALU, 'pannello dell\'elettronica'), ('Mist', MIST, 'testo secondario')],
 'NASTRO e\' un registratore a bobine. Simbolo: due bobine (anello, mozzo, tre razze) e il nastro che scende e passa sotto la testina. '
 'Logotipo NASTRO a tratto continuo arrotondato come gli altri plugin FCP; la O e\' una piccola bobina con mozzo e tre razze. '
 'Riga di famiglia Raleway 700 maiuscola. Palette: Grafite, Ambra -> Rame (sfumatura), Crema, Alluminio. '
 'Grafica: piastra grafite con due bobine NAB che girano, testine sotto il coperchio, elettronica in alluminio spazzolato con due VU '
 'a lancetta retroilluminati color ambra, manopole nere con indice crema, moduli EQ e COMP a modulo da console. Icona macOS: '
 'fondo grafite, simbolo ambra-rame.', ink=GRAFITE)
