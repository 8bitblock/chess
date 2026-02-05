import os
import requests
import cairosvg

# Assets to embed
# Using Roboto-Regular
FONT_URL = "https://raw.githubusercontent.com/googlefonts/roboto/main/src/hinted/Roboto-Regular.ttf"

# Using Lichess Cburnett SVGs (Standard, high quality)
SVG_BASE = "https://raw.githubusercontent.com/ornicar/lila/master/public/piece/cburnett"
PIECE_FILES = {
    'P': 'wP.svg', 'N': 'wN.svg', 'B': 'wB.svg', 'R': 'wR.svg', 'Q': 'wQ.svg', 'K': 'wK.svg',
    'p': 'bP.svg', 'n': 'bN.svg', 'b': 'bB.svg', 'r': 'bR.svg', 'q': 'bQ.svg', 'k': 'bK.svg',
}

def download_file(url):
    print(f"Downloading {url}...")
    headers = {
        'User-Agent': 'Mozilla/5.0'
    }
    r = requests.get(url, headers=headers)
    r.raise_for_status()
    return r.content

def to_c_array(name, data):
    hex_data = ", ".join([f"0x{b:02x}" for b in data])
    return f"const unsigned char {name}[] = {{ {hex_data} }};\nconst int {name}_len = {len(data)};\n"

def main():
    header_content = "#pragma once\n\n"

    # 1. Font
    print("Processing Font...")
    try:
        font_data = download_file(FONT_URL)
        header_content += to_c_array("ASSET_FONT_TTF", font_data)
    except Exception as e:
        print(f"Failed to download font: {e}")
        return

    # 2. Pieces
    print("Processing Pieces...")
    piece_names = {
        'P': 'wP', 'N': 'wN', 'B': 'wB', 'R': 'wR', 'Q': 'wQ', 'K': 'wK',
        'p': 'bP', 'n': 'bN', 'b': 'bB', 'r': 'bR', 'q': 'bQ', 'k': 'bK'
    }

    for key, filename in PIECE_FILES.items():
        url = f"{SVG_BASE}/{filename}"
        try:
            svg_data = download_file(url)
            # Convert SVG to PNG
            print(f"Converting {key} to PNG...")
            png_data = cairosvg.svg2png(bytestring=svg_data, output_width=128, output_height=128)

            var_name = f"ASSET_PIECE_{piece_names[key]}"
            header_content += to_c_array(var_name, png_data)
        except Exception as e:
            print(f"Failed to process piece {key}: {e}")
            return

    with open("src/embedded_assets.h", "w") as f:
        f.write(header_content)

    print("Done! src/embedded_assets.h generated.")

if __name__ == "__main__":
    main()
