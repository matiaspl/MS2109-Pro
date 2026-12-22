"""Measure relative drift from HDMI Gray-code times and 2 s audio pulse onsets.
The offsets between the two USB stream starts are unknown and cancel in drift.
"""
from pathlib import Path
from statistics import mean, median
from collections import Counter
import json,sys

def slope(rows):
    x,y=zip(*rows)
    mx,my=mean(x),mean(y)
    return sum((t-mx)*(z-my) for t,z in rows)/sum((t-mx)**2 for t in x)

def analyze(path, nominal=30000):
    v=[];a=[];stats={};audio={}
    for line in path.read_text().splitlines():
        p=line.split()
        if not p: continue
        if p[0]=='stats':
            stats=dict(zip('slots headers usb_errors scr_backsteps scr_wraps eof callbacks audio_packets words pulses'.split(),map(int,p[1:])))
        elif p[0]=='audio':
            audio={k:int(n) for k,n in (s.split('=') for s in p[2:])}
        elif p[0]=='a':
            packet,word=map(int,p[1:3])
            host=float(p[3])
            a.append((2*round(host/2),word/96000,packet/1000,host))
        elif p[0]=='v':
            slot,pts,code=map(int,p[1:4])
            host=float(p[4])
            # Choose the closest 4096-tick epoch to delivery. The counter
            # and delivery host clock share the Mac absolute timebase.
            src=(code+4096*round((host*60-code)/4096))/60
            v.append((src,pts,slot/8000,host,code))
    assert len(v)==stats['eof'] and len(a)==stats['pulses'] and len(a)>2
    assert sum(n for k,n in audio.items() if k!='errors')==stats['audio_packets']
    assert sum(int(k)*n for k,n in audio.items() if k!='errors')==stats['words']*2
    invalid=Counter(str(x[4]) for x in v if x[4]<0)
    # Discard two startup groups, keeping missing counter reads in the
    # PTS timeline. Never infer elapsed time from nominal frame counts.
    v=v[2:]
    ticks=[(y[1]-x[1])%2**32 for x,y in zip(v,v[1:])]
    pts_wraps=sum(y[1]<x[1] for x,y in zip(v,v[1:]))
    elapsed=sum(ticks)/48e6
    tv=[];t=0
    for (src,pts,slot,host,code),dt in zip(v,[0]+ticks):
        t+=dt
        if code>=0: tv.append((src,t/48e6,slot,host))
    assert len(tv)>2
    # The short pilot used CLOCK_MONOTONIC_RAW for arrival, which has a
    # different epoch. Correct a constant whole-cycle ambiguity only.
    epoch=2*round((median(h-s for s,_,_,h in a)-median(h-s for s,_,_,h in tv))/2)
    a=[(s+epoch,t,p,h) for s,t,p,h in a]
    start=max(a[0][0],tv[0][0]);end=min(a[-1][0],tv[-1][0])
    window=min(60,(end-start)/3)
    def spans(rows):
        return [(t,clock-t) for t,clock,_,_ in rows if start<=t<=end]
    def drift(rows):
        r=spans(rows)
        return slope(r)*1e6
    def phase(rows,lo,hi):
        vals=[z for t,z in spans(rows) if lo<=t<=hi]
        return mean(vals),median(vals),len(vals)
    def block(lo,hi):
        am,ad,an=phase(a,lo,hi)
        vm,vd,vn=phase(tv,lo,hi)
        return dict(start_s=lo-start,a_markers=an,v_markers=vn,mean_ms=(am-vm)*1000,median_ms=(ad-vd)*1000)
    first=block(start,start+window); last=block(end-window,end)
    blocks=[block(start+i,start+i+60) for i in range(0,int(end-start)-59,60)]
    for b in blocks:
        b['mean_ms']-=first['mean_ms'];b['median_ms']-=first['median_ms']
    def host_lag(rows):
        q=sorted(1000*(h-s) for s,_,_,h in rows)
        return [q[0],median(q),q[-1]]
    def deltas(rows,index):
        return [y[index]-x[index] for x,y in zip(rows,rows[1:])]
    ap=round((a[-1][0]-a[0][0])/2)
    return dict(transport=stats,audio_histogram=audio,
        counter_invalid=invalid,readable=len(tv),counter_steps=Counter(round(t*60) for t in deltas(tv,0)),
        pts_wraps=pts_wraps,pts_seconds=elapsed,pts_fps=len(ticks)/elapsed,
        pts_error_ppm=(len(ticks)/elapsed*1001/nominal-1)*1e6,
        pts_delta_range=[min(ticks),max(ticks)],pts_outliers=sum(abs(x-48000000*1001/nominal)>4800000*1001/nominal for x in ticks),
        packet_fps=len(ticks)/(v[-1][2]-v[0][2]),
        pulse_spacing_samples=Counter(round(dt*48000) for dt in deltas(a,1)),
        pulse_spacing_source=Counter(deltas(a,0)),pulse_periods=ap,
        sample_rate_between_pulses=(a[-1][1]-a[0][1])*48000/(2*ap),
        video_host_lag_ms=host_lag(tv),audio_host_lag_ms=host_lag(a),
        audio_vs_usb_ppm=1e6*(slope([(p,t) for _,t,p,_ in a])-1),
        video_vs_usb_ppm=1e6*(slope([(p,t) for _,t,p,_ in tv])-1),
        relative_usb_fit_ms=1000*(end-start)*(slope([(p,t) for _,t,p,_ in a])-slope([(p,t) for _,t,p,_ in tv])),
        video_source_vs_usb_ppm=1e6*(slope([(p,s) for s,_,p,_ in tv])-1),
        audio_source_vs_usb_ppm=1e6*(slope([(p,s) for s,_,p,_ in a])-1),
        common_span_s=end-start,audio_clock_ppm=drift(a),video_clock_ppm=drift(tv),
        audio_minus_video_ppm=drift(a)-drift(tv),
        fitted_drift_ms=(drift(a)-drift(tv))*(end-start)/1000,
        comparison_window_s=window,window_mean_shift_ms=last['mean_ms']-first['mean_ms'],
        window_median_shift_ms=last['median_ms']-first['median_ms'],minutes_relative_to_first=blocks)
if __name__=='__main__':
    print(json.dumps(analyze(Path(sys.argv[1])/'capture.txt',int(sys.argv[2]) if len(sys.argv)>2 else 30000),indent=2))
