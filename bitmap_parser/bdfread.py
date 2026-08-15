# 文字の字形情報を持つクラス
class BitmapGlyph:
    def __init__(self, w: int, h: int, bitmap: list[int]):
        self.w = w
        self.h = h
        self.bitmap = bitmap

# ENCODINGの数値をshift-jisで解釈してその文字を返す
def to_shift_jis(codepoint: int) -> str:
    res = []
    if codepoint < 0x2121:
        # 1 byte region
        return bytes([codepoint]).decode("shift-jis")
    
    a = (codepoint - 32) // 256 - 32
    b = (codepoint - 32) % 256

    if 0 < a <= 62:
        res.append(0x81 + ((a - 1) // 2))
    elif a <= 94:
        res.append(0xe0 + ((a - 63) // 2))
    else:
        raise ValueError
    
    if (a % 2) == 0:
        res.append(0x9e + b)
    elif 0 < b <= 63:
        res.append(0x3f + b)
    elif b <= 94:
        res.append(0x40 + b)
    else:
        raise ValueError
    return bytes(res).decode("shift-jis")

# bdfファイルを読んで文字とその字形の組を返す
def read_char(f) -> tuple[str, BitmapGlyph]:
    bitmap = []
    codepoint = w = h = -1
    while (s := f.readline()) != "":
        if s.startswith("ENCODING"):
            codepoint = int(s.split()[1]) 
        elif s.startswith("BBX"):  # bounding box
            w, h = [int(v) for v in s.split()[1:3]]
        elif s.startswith("BITMAP"):
            break
    
    if codepoint == -1 or w == -1 or h == -1:
        raise ValueError("no ENCODING or BBX before BITMAP section")
    
    char = to_shift_jis(codepoint)

    for _ in range(h):
        row = int(f.readline(), 16)
        # expects bitmap row data fits w-bit integer
        if (row < 0) or (row >= (1 << w)):
            raise ValueError(f"bitmap row data ({row:02x}) is out of {w}-bit range")
        bitmap.append(row)

    if not (s := f.readline()).startswith("ENDCHAR"):
        raise ValueError(f"expects ENDCHAR, but got {s}")
    
    return char, BitmapGlyph(w, h, bitmap)

# 字形を出力
def print_glyphs(glyphs: list[BitmapGlyph]):
    for rows in zip(*[v.bitmap for v in glyphs]):
        for i, row in enumerate(rows):
        # leftmost dot in MSB
            print("".join(reversed(["#" if row & (1 << col) else " " for col in range(glyphs[i].w)])), end = "")
        print()

# 字形をC++の配列として静的に埋め込むためのコード文字列を出力
def export_pattern(text: str, glyph_dict: dict[BitmapGlyph]):
    glyphs = [glyph_dict[c] for c in text]
    print("preview:")
    print_glyphs(glyphs)

    print(f".pattern_width = {sum([g.w for g in glyphs])},\n.pattern = {{")
    for rows in zip(*[v.bitmap for v in glyphs]):
        x = 0
        bits = 0
        arr = []
        for char_idx, char_row in enumerate(rows):
            # leftmost dot in MSB
            for col in range(w:=glyphs[char_idx].w ):
                x |= (char_row >> (w - col - 1) ) & 1
                bits += 1
                if bits == 16:
                    arr.append(f"0x{x:04x}")
                    x = 0
                    bits = 0
                else:
                    x <<= 1
        # 余った部分を左詰めで処理
        if bits != 0:
            x <<= (15 - bits)
            arr.append(f"0x{x:04x}")
        print(f"{{ {', '.join(arr)} }},")
    print("},")

# bdfファイルを読んですべての文字と字形を含むdictを返す
def parse_bdf(fn, begin=None, end=None) -> dict[str, BitmapGlyph]:
    res = {}
    with open(fn, "r") as f:
        while (s := f.readline()) != "":
            if s.startswith("STARTCHAR"):
                try:
                    char, glyph = read_char(f)
                except ValueError as e:
                    # unknown codepoint or corrupt font
                    # print(e)
                    continue
                except UnicodeDecodeError as e:
                    # not unicode compatible byte sequence
                    # print(e)
                    continue

                if (begin is not None and ord(char) < begin) or (end is not None and ord(char) >= end):
                    continue
                res[char] = glyph

    return res

glyph_dict = (parse_bdf("fonts/shnm8x16r.bdf")  # ascii, 半角カナ
    | parse_bdf("fonts/shnmk16min.bdf")  # ひらがな、カタカナ
    | parse_bdf("fonts/shnmk16.bdf", 0x4e00, 0xa000)  # 漢字はゴシックで
)

export_pattern("はつね", glyph_dict)
export_pattern("みく", glyph_dict)
