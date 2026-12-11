from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
fontpath="/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
lines=["#pragma once", "#include <stdint.h>"]
for name,chars,w,h,size,baseline in [
    ("small", "".join(chr(i) for i in range(32,127)), 10,20,16,16),
    ("big","0123456789:",30,58,48,48)]:
    f=ImageFont.truetype(fontpath,size)
    lines += [f"#define {name.upper()}_W {w}",f"#define {name.upper()}_H {h}",f"static const uint8_t {name}_font[{len(chars)}][{w*h}]={{"]
    for c in chars:
        im=Image.new("L",(w,h));ImageDraw.Draw(im).text((w/2,baseline),c,font=f,fill=255,anchor="ms")
        lines.append("{"+",".join(map(str,im.getdata()))+"},")
    lines.append("};")
Path("stage20e/font_data.h").write_text("\n".join(lines)+"\n")
