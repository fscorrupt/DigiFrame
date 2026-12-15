import sys

def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

colors = {
    'R': rgb565(255, 0, 0),
    'G': rgb565(0, 255, 0),
    'B': rgb565(0, 0, 255),
    'Y': rgb565(255, 255, 0),
    'W': rgb565(255, 255, 255),
    'K': rgb565(0, 0, 0),
    'C': rgb565(0, 255, 255),
    'O': rgb565(255, 128, 0),
    'P': rgb565(255, 128, 255),
    'D': rgb565(128, 128, 128),
    'L': rgb565(200, 200, 200),
    'b': rgb565(100, 50, 0),
    'N': rgb565(60, 120, 255),
    'T': rgb565(0, 200, 200),
    'M': rgb565(255, 60, 120),
    'A': rgb565(0, 180, 60),
    '.': 0x0000
}

emojis = {
    'heart': [
        ". R R . R R . .",
        "R R R R R R R .",
        "R R R R R R R .",
        "R R R R R R R .",
        ". R R R R R . .",
        ". . R R R . . .",
        ". . . R . . . .",
        ". . . . . . . ."
    ],
    'warning': [
        ". . . . Y . . .",
        ". . . Y Y Y . .",
        ". . Y Y K Y Y .",
        ". Y Y Y K Y Y Y",
        "Y Y Y Y K Y Y Y",
        "Y Y Y Y . Y Y Y",
        "Y Y Y Y K Y Y Y",
        ". . . . . . . ."
    ],
    'trash': [
        ". D D D D D D .",
        "L L L L L L L L",
        ". L . L L . L .",
        ". L . L L . L .",
        ". L . L L . L .",
        ". L . L L . L .",
        ". L L L L L L .",
        ". . . . . . . ."
    ],
    'tooth': [
        ". W W . . W W .",
        "W W W W W W W W",
        "W W W W W W W W",
        "W W W W W W W W",
        ". W W . . W W .",
        ". W W . . W W .",
        ". W . . . . W .",
        ". . . . . . . ."
    ],
    'cloud': [
        ". . . . . . . .",
        ". . . . L L . .",
        ". . L L W W L .",
        ". L W W W W W L",
        "L W W W W W W W",
        "L L W W W W W L",
        ". L L L L L L .",
        ". . . . . . . ."
    ],
    'sun': [
        ". Y . . Y . . Y",
        ". . Y Y Y Y . .",
        "Y Y Y O O Y Y Y",
        ". Y O O O O Y .",
        ". Y O O O O Y .",
        "Y Y Y O O Y Y Y",
        ". . Y Y Y Y . .",
        ". Y . . Y . . Y"
    ],
    'party': [
        ". C C O O Y Y .",
        "C C W W W W Y Y",
        "C K W K W K W Y",
        ". W W W W W W .",
        ". . W K K W . .",
        ". . . R R . . .",
        ". . R R R R . .",
        ". . . . . . . ."
    ],
    'bus': [
        ". Y Y Y Y Y Y .",
        "Y Y C C C C Y Y",
        "Y Y C C C C Y Y",
        "Y Y Y Y Y Y Y Y",
        "Y W Y Y Y Y W Y",
        "Y Y Y Y Y Y Y Y",
        ". K . . . . K .",
        ". . . . . . . ."
    ],
    'bell': [
        ". . . Y Y . . .",
        ". . Y Y Y Y . .",
        ". . Y Y Y Y . .",
        ". Y Y Y Y Y Y .",
        ". Y Y Y Y Y Y .",
        "Y Y Y Y Y Y Y Y",
        ". . . O O . . .",
        ". . . . . . . ."
    ],
    'meat': [
        ". . R R R R . .",
        ". R M M M W R .",
        "R M M M W W M R",
        "R M M M M M M R",
        "R M M M M M M R",
        ". R M M M M R .",
        ". . R R R R . .",
        ". . . . . . . ."
    ],
    'cat': [
        "O . . . . . . O",
        "O O . . . . O O",
        "O O O O O O O O",
        "O G O O O O G O",
        "O O O M M O O O",
        ". O O O O O O .",
        ". . O O O O . .",
        ". . . . . . . ."
    ],
    'drop': [
        ". . . N . . . .",
        ". . . N . . . .",
        ". . N C N . . .",
        ". N C N N N . .",
        ". N C N N N . .",
        ". N N N N N . .",
        ". . N N N . . .",
        ". . . . . . . ."
    ],
    'broom': [
        ". . . . . . b .",
        ". . . . . b . .",
        ". . . . b . . .",
        ". . . b . . . .",
        ". . Y Y Y . . .",
        ". Y O Y O Y . .",
        "Y O Y O Y O . .",
        ". . . . . . . ."
    ],
    'printer': [
        ". . W W W W . .",
        ". . W L L W . .",
        "D D D D D D D D",
        "D L L L L L G D",
        "D D D D D D D D",
        ". D W W W W D .",
        ". D W L L W D .",
        ". . . . . . . ."
    ],
    'bird': [
        ". . . N N . . .",
        ". . N N W N O .",
        ". N N N N N . .",
        "N C C N N . . .",
        ". N N N N . . .",
        ". . . Y . Y . .",
        ". . . . . . . .",
        ". . . . . . . ."
    ],
    'battery': [
        ". . . L L . . .",
        ". D D D D D D .",
        ". D G G G G D .",
        ". D G G G G D .",
        ". D G G G G D .",
        ". D G G G G D .",
        ". D D D D D D .",
        ". . . . . . . ."
    ],
    'lock': [
        ". . . L L . . .",
        ". . L . . L . .",
        ". . L . . L . .",
        ". Y Y Y Y Y Y .",
        ". Y Y K K Y Y .",
        ". Y Y K K Y Y .",
        ". Y Y Y Y Y Y .",
        ". . . . . . . ."
    ],
    'unlock': [
        ". . . L L . . .",
        ". . L . . L . .",
        ". . . . . L . .",
        ". Y Y Y Y Y Y .",
        ". Y Y K K Y Y .",
        ". Y Y K K Y Y .",
        ". Y Y Y Y Y Y .",
        ". . . . . . . ."
    ],
    'movie': [
        "W K W K W K W K",
        "K W K W K W K W",
        "D D D D D D D D",
        "D L L L L L L D",
        "D L L L L L L D",
        "D L L L L L L D",
        "D D D D D D D D",
        ". . . . . . . ."
    ],
    'no_entry': [
        ". . R R R R . .",
        ". R R R R R R .",
        "R R R R R R R R",
        "R W W W W W W R",
        "R W W W W W W R",
        "R R R R R R R R",
        ". R R R R R R .",
        ". . R R R R . ."
    ],
    'check': [
        ". A A A A A A .",
        "A A A A A A A A",
        "A A A A A A W A",
        "A A A A A W W A",
        "A W A A W W A A",
        "A A W W W A A A",
        "A A A W A A A A",
        ". A A A A A A ."
    ]
}

out = ""
for name, lines in emojis.items():
    out += f"const uint16_t EMOJI_{name.upper()}[64] PROGMEM = {{\n  "
    vals = []
    for line in lines:
        for char in line.split():
            vals.append(f"0x{colors[char]:04X}")
    out += ", ".join(vals)
    out += "\n};\n\n"

with open('emojis_data.txt', 'w') as f:
    f.write(out)

print("done")
