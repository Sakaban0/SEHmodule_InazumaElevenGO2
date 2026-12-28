"""Create a grayscale QR PNG with a four-module quiet zone."""
import struct, zlib
from qrcodegen import QrCode

def matrix(text):
    code = QrCode.encode_text(text, QrCode.Ecc.MEDIUM)
    size = code.get_size()
    return [bytes(0 if code.get_module(x,y) else 255 for x in range(-4,size+4))
            for y in range(-4,size+4)]

def png(text, scale=12):
    rows = matrix(text)
    n = len(rows)*scale
    def chunk(kind, data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
    # Draw the label in pixel space, keeping the outer quiet zone untouched.
    glyphs = (
        (31,16,16,31,1,1,31),
        (31,16,16,30,16,16,31),
        (17,17,17,31,17,17,17),
    )
    width = min(11, (len(rows)-8)//4+2)*scale
    unit = width//20
    height = 7*unit+2*scale
    left, top = (n-width)//2, (n-height)//2
    x0, y0 = (n-17*unit)//2, (n-7*unit)//2
    pixels = bytearray()
    for y in range(n):
        line = bytearray(b''.join(bytes([x])*scale for x in rows[y//scale]))
        if unit and top <= y < top+height:
            line[left:left+width] = b'\xff'*width
            if y0 <= y < y0+7*unit:
                for i, glyph in enumerate(glyphs):
                    bits = glyph[(y-y0)//unit]
                    for j in range(5):
                        if bits & (16 >> j):
                            x = x0+(6*i+j)*unit
                            line[x:x+unit] = b'\0'*unit
        pixels.append(0)
        pixels.extend(line)
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',n,n,8,0,0,0,0))
            +chunk(b'IDAT',zlib.compress(pixels,9))+chunk(b'IEND',b''))

