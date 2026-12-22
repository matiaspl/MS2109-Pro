from pathlib import Path
import json,sys
from collections import Counter
from statistics import mean
def fit(t):
    x=range(len(t));mx=mean(x);mt=mean(t)
    return sum((i-mx)**2 for i in x)/sum((i-mx)*(z-mt) for i,z in enumerate(t))
d=Path(sys.argv[1])
raw=(d/'irq.bin').read_bytes()
count=bytes.fromhex(json.loads((d/'status.json').read_text())['counters'])[1]
events=[(raw[i],int.from_bytes(raw[i+256:1024:256],'little')) for i in range(1,count+1)]
lines=(d/'capture.txt').read_text().splitlines()
v=[tuple(map(int,l.split()[1:4])) for l in lines if l.startswith('v ')]
a=[l for l in lines if l.startswith('a ')]
print('events',count,Counter(x for x,y in events),'IRQ timestamp',Counter(y for x,y in events).most_common(10))
print(next(l for l in lines if l.startswith('stats ')),len(a))
for i in range(0,len(v)-100,128):
    w=v[i+8:i+120]
    pts=[(x[1]-w[0][1])%2**32 for x in w]
    print(i,Counter(x for x,y in events[i//4+1:i//4+28]),round(fit(pts)*48e6,6),round(fit([x[0] for x in w])*8000,6),sum(x[2]<0 for x in w))
