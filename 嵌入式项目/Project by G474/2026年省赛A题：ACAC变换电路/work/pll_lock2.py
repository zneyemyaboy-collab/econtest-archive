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
def wrap(a): 
    a=(a+np.pi)%(2*np.pi)-np.pi; return a
for mode in ('C','A'):
    bu,bq=Bq(U),Bq(Q); theta=0.0; integ=0.0; errs=[]; lock=None
    for k in range(int(1.0*FS)):
        t=k*TS; x=AMP*np.sin(W0*t)
        ac_u,ac_q=bu.step(x),bq.step(x)
        c,s=np.cos(theta),np.sin(theta)
        u_q=-ac_u*s+ac_q*c
        if mode=='C':
            diff=u_q; integ+=diff*0.006; f=diff*1.007+integ
            if 50+f>63: f=13.0; integ=f-diff*1.007
            elif 50+f<43: f=-7.0; integ=f-diff*1.007
            theta+=(50+f)*2*np.pi*TS
        else:
            diff=-u_q; integ+=diff*0.006; f=diff*1.007+integ
            theta-=(f+0.5)*2*np.pi*TS
        theta%=2*np.pi
        e=np.degrees(wrap(theta-(W0*t-np.pi/2)))
        errs.append(e)
        if lock is None and k>int(0.05*FS) and max(abs(np.array(errs[-400:])))<10: lock=k*TS
    a=np.array(errs)
    print("mode %s: lock(10deg/20ms)=%s ms | err@100ms=%.1f deg | max|err| after 200ms=%.1f deg"%(
        mode, None if lock is None else round(lock*1e3,1), a[int(0.1*FS)], np.abs(a[int(0.2*FS):]).max()))
