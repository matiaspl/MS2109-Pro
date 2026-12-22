"""Estimate clock ratios directly from sample and frame indices, plus source markers."""
from pathlib import Path
import sys,json
from statistics import median
from analyze_sync import analyze,slope
d=Path(sys.argv[1])
p=d/'capture.txt'
# analyze_sync takes the numerator in nominal/1001. 30030/1001 is exactly 30.
result=analyze(p,30030)
video=[];audio=[]
for line in p.read_text().splitlines():
    f=line.split()
    if not f:continue
    if f[0]=='v':video.append((float(f[4]),int(f[1])/8000,int(f[2]),int(f[3])))
    if f[0]=='a':audio.append((float(f[3]),int(f[1])/1000,int(f[2])/96000))
video=video[2:]
v_rate=slope([(t[1],i) for i,t in enumerate(video)])
a_rate=slope([(t[1],t[2]*48000) for t in audio])
src_audio=slope([(x[1],round(x[0]/2)*2) for x in audio])
src_video=slope([(x[1],(x[3]+4096*round((x[0]*60-x[3])/4096))/60) for x in video if x[3]>=0])
result.update(free_running_model_fps=480000000/(6*2370*1125),
    video_frames_per_usb_second=v_rate,stereo_frames_per_usb_second=a_rate,
    stereo_frames_per_video_frame=a_rate/v_rate,
    source_seconds_per_usb_second_audio=src_audio,source_seconds_per_usb_second_gray=src_video,
    predicted_output_frame_gain=(v_rate-30*src_audio)*(video[-1][1]-video[0][1]),
    video_frames_per_audio_marker_second=v_rate/src_audio,
    video_frames_per_gray_second=v_rate/src_video)
# Keep whole-run numbers and also report each uninterrupted PTS segment.
segments=[];start=0;events=[]
for i in range(1,len(video)+1):
    if i<len(video):
        delta=(video[i][2]-video[i-1][2])%2**32
        if abs(delta-1600000)<=160000:continue
        events.append(dict(after_header_group=i+1,ticks=delta,
            packet_slots=round((video[i][1]-video[i-1][1])*8000),
            code_step=(video[i][3]-video[i-1][3])%4096))
    v=video[start:i]
    if len(v)>1:
        seconds=sum((y[2]-x[2])%2**32 for x,y in zip(v,v[1:]))/48e6
        segments.append(dict(frames=len(v),fps=(len(v)-1)/seconds,
            usb_fps=(len(v)-1)/(v[-1][1]-v[0][1])))
    start=i
result.update(pts_events=events,segments=segments)
print(json.dumps(result,indent=2))
