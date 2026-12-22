from trial import factory, image, rom
from mcs51_rom_harness import CPU
import itertools
code=image[48:48+1994]
def execute(kind, args):
    flags,state,long_header,audio,pending,init,done,mail,rate = args
    c=CPU(rom,code if kind=='native' else factory[48:48+1716])
    c.setbit(0x19,long_header)
    c.iram[0x30]=flags
    c.iram[0x32]=8|audio
    c.iram[0x33]=pending
    c.iram[0x37]=rate
    c.iram[0x36]=6 if kind=="factory" else 1
    c.iram[0x38]=state
    c.xdata[0xf1fc]=init
    c.xdata[0xf1fb]=done
    c.xdata[0xf1fa]=mail
    for a in range(0xbc,0xc0):
        c.put(a,a)
    for addr in [0x48e6]:
        c.traps[addr]=lambda m:m.ret()
    c.put(0x95,0xff)
    c.run(0xcc20)
    claimed=not(c.iram[0x32]&8)
    if claimed != (kind!='factory' and long_header):
        raise AssertionError((kind,args,'wrong route'))
    c.run(0x2cbd)
    return (c.iram[0x1b:0x1f],c.iram[0x30],c.iram[0x38],c.writes,
            [(a,v) for a,v in c.sfr_writes if a in (0x80,0x93,0xae)],
            c.iram[0x3c],c.direct(0x95),[x for x in c.calls if x in (0x703c,0x6ffc,0x48e6)],c.direct(0x81))


def check():
    for n,args in enumerate(itertools.product([0x8c,0x8f,0xce], range(4),range(2),
                        [0,4],[0,1,2,3],range(2),[0,3],range(2),[10,15,25,30,50,60]),1):
        ref=execute('factory',args)
        for k in ('native',):
            if execute(k,args)!=ref:
                raise AssertionError((k,args,ref,execute(k,args)))
    print(n,'ROM comparisons passed',flush=True)



if __name__=="__main__": check()
