"""Kleiner Leser/Schreiber fuer KiCad-S-Ausdruecke (fuer hardware/music_shield_v2_5/schematic.py)."""
import re

_TOK = re.compile(r'"(?:\\.|[^"\\])*"|[()]|[^\s()"]+')


def parse(text):
    """Text -> verschachtelte Listen; Zeichenketten behalten ihre Anfuehrungszeichen."""
    stack = [[]]
    for t in _TOK.findall(text):
        if t == '(':
            stack.append([])
        elif t == ')':
            x = stack.pop()
            stack[-1].append(x)
        else:
            stack[-1].append(t)
    return stack[0][0]


def dump(x, ind=0):
    if not isinstance(x, list):
        return x
    if all(not isinstance(e, list) for e in x):
        return '(' + ' '.join(x) + ')'
    pad = '\n' + '\t' * (ind + 1)
    out = '('
    for i, e in enumerate(x):
        if isinstance(e, list):
            out += pad + dump(e, ind + 1)
        else:
            out += (' ' if i else '') + e
    return out + '\n' + '\t' * ind + ')'


def find(x, key):
    return [e for e in x if isinstance(e, list) and e and e[0] == key]


def uq(s):
    return s.strip('"')
