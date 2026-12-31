"""Compile the four surface samples into signed, wrap-safe detail maps for windres."""
from pathlib import Path
from PIL import Image, ImageChops, ImageStat

def tile(source):
    # Cross-fade opposite ends. The central 448 pixels are unmodified.
    for _ in range(2):
        mask = Image.linear_gradient('L').resize((source.width, 64))
        seam = Image.composite(source.crop((0, 0, source.width, 64)),
                               source.crop((0, 512, source.width, 576)), mask)
        source = source.crop((0, 0, source.width, 512))
        source.paste(seam, (0, 0))
        source = source.transpose(Image.Transpose.TRANSPOSE)
    mean = round(ImageStat.Stat(source).mean[0])
    return ImageChops.add(source, Image.new('L', source.size), offset=128-mean).tobytes()

if __name__ == '__main__':
    atlas = Image.open(Path(__file__).with_suffix('.png')).convert('L')
    assert atlas.size == (1254, 1254)
    with open('finishes.bin', 'wb') as out:
        for y in (25, 652):
            for x in (25, 652):
                out.write(tile(atlas.crop((x, y, x+576, y+576))))
