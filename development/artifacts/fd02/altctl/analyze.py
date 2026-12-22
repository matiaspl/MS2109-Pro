"""Estimate delay in IRQ intervals. Write n predicts t[n+1+lag]-t[n+lag]."""
from pathlib import Path
import json,sys,statistics as st
d=Path(sys.argv[1])
raw=(d/'irq.bin').read_bytes()
last=bytes.fromhex(json.loads((d/'status.json').read_text())['counters'])[0]
idx=[(last+1+j)%256 for j in range(256)]
bits=[raw[i]-66 for i in idx]
assert bits==[(i^((i>>3) if i&128 else 0))&1 for i in idx]
t=[int.from_bytes(raw[i+256:1024:256],'little') for i in idx]
dt=[((b-a)%2**24)*256 for a,b in zip(t,t[1:])]
print('last',last,'range',min(dt),max(dt))
for area,keep in [('all',lambda i:True),('alternating',lambda i:i<127),('marked',lambda i:i>=128)]:
    print(area)
    for lag in range(-2,6):
        pairs=[(bits[j-lag],v) for j,v in enumerate(dt) if 0<=j-lag<256 and keep(idx[j-lag])]
        err=[v-1599750-675*b for b,v in pairs]
        print(lag,len(pairs),*[round(st.mean(v for b,v in pairs if b==k),2) for k in (0,1)],'MAE',round(st.mean(map(abs,err)),2),'wrong side',sum(abs(e)>337 for e in err))
