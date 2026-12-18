import numpy as np
from scipy import signal
from scipy.io.wavfile import write
R=48000; N=int(R*27.5); song=np.zeros((N,2));fx=song.copy()
rng=np.random.default_rng(1296)
pi=np.pi
def clock(d):return np.arange(int(R*d))/R
def add(st,v,pan=0,a=fx):
 i=round(st*R);n=min(len(v),N-i)
 if n<2:return
 if i<0:v=v[-i:];n+=i;i=0
 a[i:i+n,0]+=v[:n]*(1-pan)**.5;a[i:i+n,1]+=v[:n]*(1+pan)**.5
def env(t,att,dec,fall=.02):
 return (1-np.exp(-t/att))*np.exp(-t/dec)*np.minimum(1,(t[-1]-t)/fall)
def tone(st,note,amp=.05,d=.45,kind=0,pan=0):
 t=clock(d*4+.15)
 hz=440*2**((note-69)/12); w=2*pi*hz*t
 if kind==0:
  v=(.78*np.sin(w+.32*np.exp(-t*6)*np.sin(w*2.004))+.19*np.sin(2.002*w)*np.exp(-4*t)+.09*np.sin(3.018*w)*np.exp(-9*t)+.08*np.sin(w*4.12)*np.exp(-16*t)) *env(t,.004,d)
 elif kind==1:
  v=(np.sin(w)+.44*np.sin(w*2.002)*np.exp(-t*8)+.31*np.sin(w*3.008)*np.exp(-t*11)+.12*np.sin(w*4.01)*np.exp(-t*14))*env(t,.002,d)
 elif kind==2:
  w=w+.016*np.sin(29*t)
  v=.28*sum(np.sin(w*f+f*3)+.23*np.sin(w*2*f) for f in [.995,.999,1.002,1.004])*env(t,.185,d,.34)
 elif kind==3:
  v=(np.sin(w+.018*np.sin(32*t))+.12*np.sin(2*w)+.09*np.sin(3*w))*env(t,.037,d,.13)
 else:
  v=(np.sin(w)*.74+np.sin(2.68*w)*.19*np.exp(-5*t)+np.sin(4.988*w)*.07*np.exp(-9*t))*env(t,.0018,d)
 add(st,v*amp,pan,song)
def noise(d,lo,hi):
 a=signal.sosfilt(signal.butter(2,[lo,hi],btype='bandpass',fs=R,output='sos'),rng.normal(size=int(R*d)))
 return a/(a.std()+1e-7)
def per(st,hz,amp,dec=.064,click=1,pan=0):
 t=clock(dec*6)
 a=np.sin(2*pi*hz*(t+.008*(1-np.exp(-t*154))))*env(t,.001,dec)
 b=noise(dec*6,500,4400)*env(t,.001,dec*.28)*.17
 add(st,amp*(a+click*b),pan)
def drop(st,hz,amp,d=.09,pan=0):
 t=clock(d)
 add(st,amp*np.sin(2*pi*hz*(t+.34*t*t/d))*env(t,.001,d*.22),pan)
def water(st,strength=1):
 for pan in [-.42,.42]:
  for lo,hi,d,amp in [(140,870,.6,.065),(1100,7900,.75,.028),(520,2300,.35,.044)]:
   t=clock(d);v=noise(d,lo,hi)*env(t,.01,d*.26)
   add(st,v*amp*strength,pan)
 for q in range(65):
  pos=rng.uniform(.01,.8);addp=rng.uniform(-.6,.6)
  drop(st+pos,rng.uniform(360,2850),strength*(.034-.035*pos),rng.uniform(.028,.096),addp)
for k in [-1,1]:
 t=clock(27.5)
 for l,h,v in [(3100,9700,.0022),(260,1300,.0048)]:
  add(0,noise(27.5,l,h)*v*(.75+.16*np.sin(t*4.1))*(.97-.65*(t>14.58)),k*.85)
for n in range(300):drop(rng.uniform(0,14.3),rng.uniform(380,1770),rng.uniform(.001,.008),rng.uniform(.05,.15),rng.uniform(-.85,.85))
def bird(st,hz,pan):
 for j in range(3):
  t=clock(.137);w=2*pi*hz*(t+.37*t*t/.137)*(.96**j)
  add(st+j*.176,.012*np.sin(w)*np.sin(pi*t/.137)**2,pan)
bird(1.71,2300,.6);bird(23.75,2760,-.4);bird(25.14,2240,.46)
def yip(st,hz,d,amp):
 t=clock(d);q=t/d
 f=hz*(.78+.45*np.sin(q*pi*1.28)+.016*np.sin(t*155)+.013*rng.normal(size=len(t)))
 w=2*pi*np.cumsum(f)/R
 a=0
 for h in range(1,14):
  a=a+np.sin(w*h+.27*h)*(.19/h+.28*np.exp(-((h*hz-1100)/480)**2)+.23*np.exp(-((h*hz-2200)/570)**2))
 v=np.tanh(1.7*a+noise(d,220,2600)*.148)*env(t,.013,d*.49,.07)
 add(st,v*amp,.11)
def swoosh(st,d):
 t=clock(d);add(st,noise(d,220,1900)*.024*np.sin(pi*t/d)**3)
swoosh(.22,.43);water(.653,1.0);per(.679,124,.13,.095)
for j in range(5):drop(1.12+.156*j,740+165*j,.021)
yip(4.88,548,.20,.18);yip(5.26,620,.15,.135)
for st,en,dt in [(5.58,9.97,.191),(14.5,17.25,.202),(17.29,18.36,.181),(23,27.16,.297)]:
 for j,s in enumerate(np.arange(st,en,dt)):
  per(s,190+j%2*31,.056 if st<23 else .031,.035,2.3,(-1)**j*.18)
  per(s+.064,360,.028,.018,2,(-1)**j*.22)
  if st<19:drop(s+.012,2240,.011,.081,.23)
for st in [7.02,8.16,9.95,14.34,16.0,23.0]:swoosh(st-.05,.23)
per(10.59,145,.093,.044,3)
per(11.77,332,.044,.038,2)
water(12.5,.45)
for j in range(6):drop(12.89+j*.157,rng.uniform(580,1420),.036,.074,-.28)
per(19.064,168,.14,.065,1.9);per(19.16,251,.045,.045)
yip(19.88,578,.14,.128)
for j in range(10):
 per(23.0+j*.428,126,.09/(1+.26*j),.052,1.7,(-1)**j*.22)
# music for strings, mallets, plucked bass and reed
ch=[(50,57,62,66),(47,54,62,66),(43,55,59,62),(50,57,62,66),(45,57,61,64),(47,54,62,66),(43,55,59,62),(50,57,62,66),(45,52,57,61),(43,55,59,62),(50,57,62,66),(43,55,59,62),(45,52,57,61),(38,57,62,66)]
mel=[[(.03,81),(.26,78),(.51,74),(1.23,69),(1.51,66)],[(.28,74),(.84,73),(1.5,71)],[(.26,71),(1.48,74),(1.73,76)],[(0,78),(.25,81),(.5,78),(1,74),(1.45,69),(1.76,74)],[(0,76),(.51,73),(.73,74),(1,76),(1.25,81),(1.5,85)],[(0,83),(.51,78),(1,74)],[(.53,71),(.78,74),(1.02,79),(1.52,83)],[(0,81),(.43,78),(.7,76),(1,74),(1.75,69)],[(0,73),(.25,74),(.51,76),(1,73),(1.53,69),(1.77,73)],[(0,71),(.47,74),(1.46,79)],[(.04,78),(.61,81),(1,86)],[(0,83),(.48,79),(1,74),(1.5,71)],[(0,73),(.51,76),(.78,78),(1,81),(1.55,73)],[(0,74),(.18,78),(.35,81),(.52,86)]]
for i,c in enumerate(ch):
 st=i*2;fast=i in [3,4,7,8]
 for j,k in enumerate(c):
  tone(st+.028*j,k,.027 if j else .049,.93 if not fast else .64,2,(-1)**j*.49)
 if i==5:continue
 for j,k in enumerate([c[0],c[2],c[1],c[3]]):
  tone(st+j*.5,k,.071 if j==0 else .039,.29 if not fast else .145,1,(-1)**j*.23)
  if fast:
   tone(st+.25+.5*j,c[2+j%2]+12,.017,.082,4,.29)
   per(st+j*.5,82,.075,.065,.19)
   tt=clock(.056);add(st+j*.5+.255,noise(.056,5500,9500)*.014*env(tt,.002,.015),-.37,song)
for i,m in enumerate(mel):
 for dt,k in m:
  fast=i in [3,4,7,8];st=i*2+dt
  tone(st,k,.065,.165 if fast else .415,0,-.08)
  tone(st+.014,k-12,.031,.16 if fast else .39,3,.18)
  if i in [6,10,13]:tone(st+.04,k+12,.021,.46,4,.33)
for j,n in enumerate([78,81,86,90]):tone(21.1+j*.065,n,.034,.47,4,.13)
for a in [fx,song]:
 for d,g in [(.051,.093),(.136,.086),(.227,.084),(.322,.053),(.472,.039),(.62,.029)]:
  j=int(R*d);a[j:]+=a[:-j,::-1]*g
out=fx+song
out*=np.minimum(1,np.arange(N)[::-1]/(.72*R))[:,None]
v=np.tanh(out*1.5)
write('mix.wav',R,np.int16(v*32000))
