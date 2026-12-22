"""Reproduce the observed GET_MAX offset from the native timing call."""
from pathlib import Path
from mcs51_rom_harness import CPU
root=Path(__file__).resolve().parents[2]
rom=(root/'backups/ms2109-maskrom.bin').read_bytes()

def probe(code,width=1280):
    c=CPU(rom,code)
    c.put(0x81,0x3c)
    c.iram[0x37]=50
    c.iram[0x36]=5
    c.xdata[0xc6af:0xc6b3]=bytes.fromhex('07800438')
    c.xdata[0xc6aa]=1
    c.xdata[0xc6c4:0xc6c8]=width.to_bytes(2,'big')+bytes.fromhex('03c0')
    c.iram[8:12]=bytes.fromhex('0000a183')
    c.setreg(7,0x14)
    for addr in [0x52dd,0x48e6,0x5884,0x603c,0x69fb]:
        c.traps[addr]=lambda m:m.ret()
    c.run(0xcc00)
    saved=bytes(c.iram[8:12])
    c.iram[0x11:0x13]=bytes.fromhex('001a')
    c.xdata[0xc000:0xc002]=bytes.fromhex('001a')
    c.xdata[0xc020:0xc03a]=bytes.fromhex('00000101151605000000000000000000000000483f00000c0000')
    c.xdata[0xc03a:0xc03a+1211]=(Path(__file__).with_name('ep0.bin')).read_bytes()
    c.setreg(3,1)
    c.setreg(2,0xc0)
    c.setreg(1,0x20)
    c.setreg(7,26)
    c.run(0x49c2)
    return saved,bytes(c.output),bytes(c.xdata[0xde00:0xde05])
