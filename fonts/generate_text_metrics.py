#!/usr/bin/env python3
"""Write the metrics the engine measures text with, from the font files that draw it.

The engine measures text by data/text/Times.xml and its bold and italic faces. "Times" is the family it names in the SVG,
so the metrics have to be those of the font that draws this family. They are read from its TrueType files: for each
character the font has, its advance and the box of its outline, in font units. Standard library only.

    generate_text_metrics.py REGULAR.ttf BOLD.ttf ITALIC.ttf BOLD_ITALIC.ttf [-o FOLDER]

data/text is of Tinos 1.340, which has the advances of Times New Roman and draws "Times" in MuseNote and MuseSync.
(MuseNote patch 326, RC480. The files before it came from generate_text_font.sh, whose second half is not here any more.
They named each character beyond ASCII by its UTF-8 bytes, "é" as C3A9, so none was found, and gave 25 to 53 no advance.)
"""
import argparse, pathlib, struct

FACES = ('Times', 'Times-bold', 'Times-italic', 'Times-bold-italic')
# Unicode's Default_Ignorable_Code_Point below its tags: characters a renderer shows nothing of, whatever the font has for
# them (a soft hyphen, a zero-width space, a joiner)
IGNORABLE = ((0xAD, 0xAD), (0x34F, 0x34F), (0x61C, 0x61C), (0x115F, 0x1160), (0x17B4, 0x17B5), (0x180B, 0x180F),
             (0x200B, 0x200F), (0x202A, 0x202E), (0x2060, 0x206F), (0x3164, 0x3164), (0xFE00, 0xFE0F), (0xFEFF, 0xFEFF),
             (0xFFA0, 0xFFA0), (0xFFF0, 0xFFF8), (0x1BCA0, 0x1BCA3), (0x1D173, 0x1D17A))


def read(data, form, at):
    return struct.unpack_from('>' + form, data, at)


def tables(data):
    count, = read(data, 'H', 4)
    entries = (read(data, '4sIII', 12 + 16 * i) for i in range(count))
    return {tag.decode('latin-1'): offset for tag, _, offset, _ in entries}


def glyphOfCharacter(data, cmap):
    """{code point: glyph} of the font's Unicode cmap: format 12 (all planes) where it has one, else format 4"""
    count, = read(data, 'H', cmap + 2)
    subtables = []
    for i in range(count):
        platform, encoding, offset = read(data, 'HHI', cmap + 4 + 8 * i)
        form, = read(data, 'H', cmap + offset)
        if (platform == 0 or (platform, encoding) in ((3, 1), (3, 10))) and form in (4, 12):
            subtables.append((form, cmap + offset))
    form, at = max(subtables)
    glyphs = {}
    if form == 12:
        for i in range(read(data, 'I', at + 12)[0]):
            first, last, glyph = read(data, 'III', at + 16 + 12 * i)
            glyphs.update((first + k, glyph + k) for k in range(last - first + 1))
        return glyphs
    segments = read(data, 'H', at + 6)[0] // 2
    ends = read(data, f'{segments}H', at + 14)
    starts = read(data, f'{segments}H', at + 16 + 2 * segments)
    deltas = read(data, f'{segments}H', at + 16 + 4 * segments)
    ranges = at + 16 + 6 * segments
    for i, (first, last, delta) in enumerate(zip(starts, ends, deltas)):
        offset, = read(data, 'H', ranges + 2 * i)
        for code in range(first, last + 1):
            glyph = code
            if offset: glyph, = read(data, 'H', ranges + 2 * i + offset + 2 * (code - first))
            if glyph or not offset: glyphs[code] = (glyph + delta) % 0x10000
    return glyphs


def nameOf(data, name):
    """the font's full name and version (name IDs 4 and 5, Windows Unicode)"""
    count, strings = read(data, 'HH', name + 2)
    found = {}
    for i in range(count):
        platform, _, _, ident, length, offset = read(data, '6H', name + 6 + 12 * i)
        if platform == 3: found[ident] = data[name + strings + offset:][:length].decode('utf-16-be')
    return f"{found[4]}, {found[5].split(';')[0]}"


def metrics(path):
    """a face's name, units per em, and {code point: (x, y, width, height, advance)}"""
    data = path.read_bytes()
    at = tables(data)
    unitsPerEm, = read(data, 'H', at['head'] + 18)
    longOffsets, = read(data, 'h', at['head'] + 50)
    count, = read(data, 'H', at['maxp'] + 4)
    offsets = read(data, f"{count + 1}{'I' if longOffsets else 'H'}", at['loca'])
    advances = [read(data, 'H', at['hmtx'] + 4 * i)[0] for i in range(read(data, 'H', at['hhea'] + 34)[0])]
    characters = {}
    for code, glyph in sorted(glyphOfCharacter(data, at['cmap']).items()):
        if code < 0x20 or glyph == 0: continue  # (a control character, or none)
        left = bottom = right = top = 0
        if offsets[glyph] != offsets[glyph + 1]:  # (else it has no outline, as a space)
            start = at['glyf'] + offsets[glyph] * (1 if longOffsets else 2)
            left, bottom, right, top = read(data, '4h', start + 2)
        characters[code] = (left, bottom, right - left, top - bottom, advances[min(glyph, len(advances) - 1)])
    characters[0x09] = characters[0x20]  # (SVG 1.1 §10.15: a tab is drawn as a space)
    characters.update((code, (0, 0, 0, 0, 0)) for first, last in IGNORABLE for code in range(first, last + 1))
    return nameOf(data, at['name']), unitsPerEm, characters


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('fonts', nargs=4, type=pathlib.Path, metavar='FONT', help='regular, bold, italic, bold italic')
    parser.add_argument('-o', '--output', type=pathlib.Path, default=pathlib.Path(__file__).parent.parent / 'data/text')
    options = parser.parse_args()
    for face, path in zip(FACES, options.fonts):
        name, unitsPerEm, characters = metrics(path)
        lines = ['<?xml version="1.0" encoding="UTF-8"?>', f'<!-- {name} (fonts/generate_text_metrics.py) -->',
                 f'<bounding-boxes font-family="Times" units-per-em="{unitsPerEm}">']
        lines += [f'   <g c="{code:02X}" x="{x}" y="{y}" w="{w}" h="{h}" h-a-x="{advance}" />'
                  for code, (x, y, w, h, advance) in sorted(characters.items())]
        (options.output / f'{face}.xml').write_text('\n'.join(lines) + '\n</bounding-boxes>\n', encoding='utf-8')
        print(f'{face}.xml: {name}, {len(characters)} characters')
