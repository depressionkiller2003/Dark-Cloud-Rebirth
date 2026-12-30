from surfaces import *
assert np.array_equal(z,(np.fromfile(stage/'Mainland.r16','<u2').reshape(N,N).astype(float)-32768)/64+220)
y,x=np.ogrid[:N,:N]
assert np.all(z[np.hypot(x*scale-2050,y*scale-4650)<259]==86)
for i,a in [(0,g['road0'][:700]),(3,g['road3'][720:][::-1]),(4,g['road4'])]:
 h=ground(*a[:,:2].T)
 if i==0:
  _,b,e=decks[0];h[b:e+1]=a[b:e+1,2]
 print(i,'gate',h[0],'metres',np.linalg.norm(np.diff(a[:,:2],axis=0),axis=1).sum(),'max grade',abs(np.diff(h)).max()/2,'error',abs(h-a[:,2]).max())
 assert abs(h[0]-86)<.1 and abs(h-a[:,2]).max()<.15
for i in range(3):
 a=g['flow'+str(i)]
 assert np.diff(a[:,2]).max()<=0 and (ground(*a[:,:2].T)-a[:,2]).max()<0
r=np.arange(5,3200,4);t=np.arange(0,360,45)[:,None]*np.pi/180
print('skyline angles from village centre N clockwise',np.degrees(np.arctan((ground(2050+r*np.sin(t),4650-r*np.cos(t))-87.7)/r)).max(axis=1).round(1))
print('elevation range',z.min(),z.max())
