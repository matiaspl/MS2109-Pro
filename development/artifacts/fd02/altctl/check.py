from trial import image,rom,validate
from mcs51_rom_harness import CPU
from check_ms2109_switch import probe
code=image[48:48+validate(image)]
assert code[64:72]==rom[0x5618:0x5620] and image[4]==21
for stream in (0,1):
    for high in (8,9):
        for low in range(256):
            c=CPU(rom,code)
            c.put(0x81,0x3c)
            c.setbit(0x12,stream)
            c.xdata[0xfd02:0xfd04]=bytes([low,high])
            c.xdata[0xde10:0xde12]=bytes([127,31])
            for j,x in enumerate(b'abc'):c.put(0xbd+j,x)
            c.run(0xcc40)
            assert c.iram[0x38]==1
            allow=stream and high==9 and low in (66,67)
            assert c.xdata[0xfd02]==(66 if allow else low)
            if allow:assert c.xdata[0xd880:0xdc00:256]==bytes([66])+b'abc'
            assert c.direct(0x81)==0x3c
for width in (640,720,800,1024,1280,1360,1600,1920):
    assert probe(code,width)[0]==bytes.fromhex('0000a183')
print('1024 step checks and 8 EP0 cases passed')
c=CPU(rom,code)
c.put(0x81,0x3c)
c.setbit(0x12,1)
c.xdata[0xfd02:0xfd04]=bytes([66,9])
c.xdata[0xde10:0xde12]=bytes(2)
for i in range(1,901):
    c.writes.clear()
    c.run(0xcc40)
    assert c.xdata[0xfd02]==66+((i^((i>>3) if i&128 else 0))&1)
    assert not any(a==0xfd00 for a,v in c.writes)
    assert c.xdata[0xd800+(i%256)]==c.xdata[0xfd02]
print('900 IRQs verified')
