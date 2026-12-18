import numpy as np
TS=50e-6; FS=1/TS; W0=2*np.pi*50.0; AMP=51.0
U=dict(gain=1.0,B0=0.010982881827120,B1=0.0,B2=-0.010982881827120,A1=-1.977790221205283,A2=0.978034236345759)
Q=dict(gain=1.0e-03,B0=0.08625935215831610,B1=0.1725187043166322,B2=0.08625935215831610,A1=-1.977790221205283,A2=0.978034236345759)
class Bq:
    def __init__(s,co): s.co=co; s.w=[0.0,0.0,0.0]
    def step(s,x):
        co=s.co; s.w[0]=x-co['A1']*s.w[1]-co['A2']*s.w[2]
        y=co['gain']*(co['B0']*s.w[0]+co['B1']*s.w[1]+co['B2']*s.w[2])
        s.w[2]=s.w[1]; s.w[1]=s.w[0]; return y
bu,bq=Bq(U),Bq(Q); theta=0.0; integ=0.0
lock=None; errs=[]
for k in range(int(0.6*FS)):
    t=k*TS; x=AMP*np.sin(W0*t)
    ac_u,ac_q=bu.step(x),bq.step(x)
    c,s=np.cos(theta),np.sin(theta)
    u_q=-ac_u*s+ac_q*c
    diff=u_q; integ+=diff*0.006; f=diff*1.007+integ
    if 50+f>63: f=13.0; integ=f-diff*1.007
    elif 50+f<43: f=-7.0; integ=f-diff*1.007
    theta+= (50+f)*2*np.pi*TS; theta%=2*np.pi
    c,s=np.cos(theta),np.sin(theta)
    # 相位误差: cos_theta 与 sin(wt) 的夹角
    e=np.degrees(np.arccos(np.clip(c*np.sin(W0*t)+s*np.cos(W0*t),-1,1)))
    errs.append(e)
    if lock is None and k>int(0.02*FS) and max(errs[-200:])<5.0: lock=k*TS
print("lock time (err<5deg hold 10ms) = %s ms"%(None if lock is None else round(lock*1e3,1)))
print("phase err after 100ms = %.1f deg, after 300ms = %.1f deg"%(errs[int(0.1*FS)],errs[int(0.3*FS)]))
print("max err after 100ms = %.1f deg"%max(errs[int(0.1*FS):]))
