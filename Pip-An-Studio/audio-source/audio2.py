s=open("music.py").read()
exec(s[:s.index("for k in [-1,1]:")].replace("27.5","26.0")+s[s.index("def yip"):s.index("swoosh(.22")])
t=clock(26)
def step(a,b):return np.clip((t-a)/(b-a),0,1)
for p in [-.78,.78]:
 for lo,hi,g in [(145,860,.008),(1350,8300,.0095),(5100,12100,.0026)]:
  add(0,noise(26,lo,hi)*g*(1+.14*np.sin(t*3+p))*(1-.52*step(8.7,10.35)+.44*step(14,16)-.78*step(21.8,22.15)),p)
 for j in range(396):
  st=rng.uniform(0,25.9);u=clock(.057)
  add(st,noise(.057,1400,8200)*env(u,.0008,.008)*rng.uniform(.002,.026)*(.19 if st>22 else 1),p)
for i in range(42):
 st=rng.uniform(8.78,14)
 per(st,rng.uniform(410,795),rng.uniform(.003,.017),.019,1.4,rng.uniform(-.7,.7))
for i in range(3):
 t=clock(3.4);add(2.49+i*.213,noise(3.4,34,105+18*i)*env(t,.094,.66)*.063,(-1)**i*.32)
for st in [3.53,4.16,4.79,5.42,6.01,14.55,15.05,15.55,16.05,16.55,18.56,19.06,19.56,20.06,20.56,21.06,21.56]:
 per(st,123,.088,.047,1.42)
 t=clock(.21);add(st,noise(.21,430,3920)*env(t,.007,.043)*.028,-.25)
 for k in range(4):drop(st+.016+k*.018,rng.uniform(550,1580),.019,.049)
for st in np.arange(17.58,22,.27):per(st,280,.041,.028,2,.36)
for st,h,d in [(.32,620,.48),(.97,557,.52),(5.81,670,.41),(7.75,598,.32)]:
 t=clock(d);f=h*(.84+.24*np.sin(pi*t/d)+.023*np.sin(t*56))
 w=2*pi*np.cumsum(f)/R;add(st,.046*(np.sin(w)+.22*np.sin(2*w)+.13*np.sin(3*w))*np.sin(pi*t/d)**1.36,.13)
swoosh(8.58,.6);yip(12.08,596,.17,.12);yip(17.76,621,.18,.15);yip(18.03,721,.13,.105)
for st in [22.28,23.96]:
 t=clock(1.3);add(st,(noise(1.3,100,540)*.011+.009*np.sin(2*pi*178*t+4*np.sin(t*15)))*np.sin(t*pi/1.3)**2,-.26)
for j in range(36):per(rng.uniform(22.02,25.7),rng.uniform(300,670),.005,.017,4,.71)
ch=[(45,52,60,64),(41,53,57,60),(48,55,60,64),(43,55,59,62),(41,53,57,60),(48,55,60,64),(41,53,57,60),(43,55,59,62),(45,52,60,64),(41,53,57,60),(43,55,59,62),(48,55,60,64),(36,55,60,64)]
mel=[[76,72,69],[],[72,76,79],[74,71],[69,72,77],[76,79,84],[81,79,77,72],[74,79,83],[84,76],[77,81,84,81],[79,74,71,74],[76,72,67],[72]]
for i,c in enumerate(ch):
 for j,k in enumerate(c):
  tone(2*i+j*.042,k,.024 if j else .043,1.03,2,.43*(-1)**j)
 if i not in [1,8]:
  for j,k in enumerate([c[0],c[2],c[1],c[3]]):
   tone(2*i+j*.5,k,.051 if not j else .028,.38,1 if 5<=i<11 else 0,.25*(-1)**j)
 for j,k in enumerate(mel[i]):
  st=2*i+[.08,.64,1.16,1.66][j]
  tone(st,k,.061,.42,0,-.16)
  tone(st+.03,k-12,.023,.43,3,.2)
  if i in [5,9,11,12]:tone(st+.035,k+12,.016,.51,4,.39)
for j,k in enumerate([72,76,79,84,88]):tone(22.03+.096*j,k,.026,.61,4,.32)
exec(s[s.index("for a in [fx,song]"):].replace("mix.wav","soundtrack2.wav"))
write('rain.wav',R,np.int16(30000*np.tanh(fx*1.9)*np.minimum(1,np.arange(N)[::-1]/(.62*R))[:,None]))
