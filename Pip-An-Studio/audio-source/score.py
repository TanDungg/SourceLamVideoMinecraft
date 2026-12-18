s=open("audio2.py").read().replace('26.0','42.0').replace('clock(26)','clock(42)').replace('noise(26,','noise(42,').replace('step(21.8,22.15)','step(34.25,36)').replace('range(396)','range(640)').replace('0,25.9','0,41.9').replace('st>22','st>35')
s=s.replace('18.56,19.06,19.56,20.06,20.56,21.06,21.56','20.55,20.89,21.23,21.58,21.92,22.27,22.61,22.95,23.29,*np.arange(29.53,35.96,.533)').replace('np.arange(17.58,22,.27)','[*np.arange(19.06,21.46,.258),*np.arange(29.5,35.96,.353)]')
s=s.replace('yip(17.76,621,.18,.15);yip(18.03,721,.13,.105)','''yip(18.47,591,.19,.153);yip(18.77,628,.14,.122)
yip(22.99,673,.18,.123);yip(27.77,718,.21,.104)
def mew(st,d,pan,pitch,level):
 t=clock(d);q=t/d
 f=pitch*(.73+.36*np.sin(np.pi*(q**.64))-.18*q+.02*np.sin(42*t))
 w=2*pi*np.cumsum(f)/R
 v=np.sin(w)+.46*np.sin(2*w+.1)+.23*np.sin(3*w+.4)+.15*np.sin(4*w+.9)
 add(st,v*level*(np.sin(pi*q)**.83),pan)
mew(1.85,.44,-.62,840,.013)
mew(17.54,.61,-.51,840,.052)
mew(21.78,.72,.02,867,.082)
mew(25.49,.46,-.35,939,.062)
mew(36.27,.56,.24,746,.037)
for st in [*np.arange(24.54,26.49,.51),*np.arange(29.61,36,.197)]:
 per(st,398,.023,.026,2,-.2)
swoosh(18.88,.33);swoosh(24.04,.43)
per(34.61,102,.091,.12,1.43)
for j in range(2):
 t=clock(2.7)
 add(37.95+j*.52,.017*np.sin(2*pi*97*t)*(1+.64*np.sin(2*pi*23*t))*np.sin(pi*t/2.7)**2, .25)''')
s=s.replace('22.28,23.96','36.56,38.01,39.73').replace('22.02,25.7','36.02,41.7').replace('tone(22.03','tone(36.03')
s=s.replace('for i,c in enumerate(ch):','''ch=ch[:9]+[ch[k] for k in [0,1,0,1,2,3,1,3,4,2,1,12]]
mel=mel[:9]+[[],[69,71,72,76],[72],[69,72],[77,76,72],[74,79],[81,77,72,69],[71,74,79,83],[84,79,76],[76,72,67],[69,72,77],[72]]
for i,c in enumerate(ch):''').replace('i not in [1,8]','i not in [1,8,9,11]').replace('5<=i<11','5<=i<17').replace('5,9,11,12','5,13,17,18,20').replace('soundtrack2.wav','longmix.wav').replace('rain.wav','longfx.wav')
exec(s)
