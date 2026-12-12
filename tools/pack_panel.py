"""Pack original textures into uncompressed RGBA for offline OpenGL. Requires Pillow at build time only."""
from pathlib import Path
import sys
from PIL import Image
plate, controls, dest = map(Path, sys.argv[1:])
with dest.open('xb') as out:
    out.write(b'HEMGL005')
    for path in (plate, controls):
        with Image.open(path) as img:
            if img.size != (2720,1530):
                raise ValueError('Expected 2720 by 1530')
            out.write(img.convert('RGBA').tobytes())
