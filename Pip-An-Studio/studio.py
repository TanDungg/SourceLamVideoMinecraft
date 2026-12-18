import os,subprocess as sp,sys,shutil,time,argparse
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
p=argparse.ArgumentParser()
p.add_argument("film",choices=["rain","boot"],nargs="?",default="rain")
p.add_argument("--width",type=int,choices=[360,540,720,1080,1440],default=720)
p.add_argument("--threads",type=int,choices=range(1,9),default=3)
p.add_argument("--full",action="store_true")
p.add_argument("--sfx",action="store_true",help="Rain only")
a=p.parse_args()
if a.sfx and a.film!="rain":p.error("SFX track is available for rain only.")
for app in ['g++','ffmpeg','ffprobe']:
 if not shutil.which(app):sys.exit("Missing from PATH: "+app+" (see README.md)")
os.environ['OMP_NUM_THREADS']=str(a.threads)
out=Path('output')
out.mkdir(exist_ok=True)
def compile_cpp(name):
 src=Path(name+'.cpp')
 exe=(out/(name+('.exe' if os.name=='nt' else ''))).resolve()
 if not exe.exists() or src.stat().st_mtime>exe.stat().st_mtime:
  sp.run(['g++','-std=gnu++17','-w','-O3','-ffast-math','-fopenmp',str(src),'-o',str(exe)],check=True)
 return str(exe)
rain=a.film=='rain'
total=1008 if rain else 660
clips=([('opening',0,420),('rain',420,total)] if rain else [('boot',0,total)]) if a.full else [(a.film,528 if rain else 264,600 if rain else 336)]
clips=[(compile_cpp(n),l,r) for n,l,r in clips]
w=a.width
rw=1800 if a.full and not rain and w==1440 else w
track=('longfx.wav' if a.sfx else 'longmix.wav') if rain else 'mix.wav'
frames=sum(r-l for _,l,r in clips)
target=out/('%s-%s-%d-%s.mp4'%(a.film,'full' if a.full else 'test',w,time.time_ns()))
fade=.7 if rain else .48
vf=f'scale={w}:{w*16//9}:out_color_matrix=bt709:flags=lanczos+accurate_rnd,format=yuv420p,eq=contrast=1.048:saturation=1.09'
if a.full:vf+=f',fade=t=out:st={frames/24-fade}:d={fade}'
cmd=['ffmpeg','-v','error','-nostdin','-f','rawvideo','-pixel_format','rgb24','-framerate','24','-video_size',f'{rw}x{rw*16//9}','-i','pipe:0','-ss',str(clips[0][1]/24),'-t',str(frames/24),'-i',track,'-filter_threads','1','-vf',vf,'-c:v','libx264','-crf','15','-preset','veryfast','-threads','2','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-af','loudnorm=I=-16:TP=-1.8:LRA=9,aresample=48000','-c:a','aac','-b:a','192k','-movflags','+faststart',str(target)]
start=time.monotonic()
with sp.Popen(cmd,stdin=sp.PIPE) as enc:
 try:
  for exe,l,r in clips:sp.run([exe,str(rw),'a',str(l),str(r)],stdout=enc.stdin,check=True)
 finally:enc.stdin.close()
 if enc.wait():sys.exit('Encoding failed')
dt=time.monotonic()-start
count=int(sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=nb_frames','-of','csv=p=0',str(target)]))
if count!=frames:sys.exit('Frame count mismatch')
report=f'{target} | {frames} frames | {dt:.1f}s | {frames/dt:.2f} fps | threads {a.threads}'
print(report)
with open(out/'results.txt','a') as log:print(report,file=log)
