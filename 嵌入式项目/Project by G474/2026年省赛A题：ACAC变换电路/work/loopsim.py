import math
TS=50e-6; FS=1.0/TS; W0=2*math.pi*50.0; AMP=51.0
KP,KR,WC=15.0,400.0,10.0
HC=[(150.0,300.0),(250.0,300.0),(350.0,300.0)]
def qinit(Kp,Kr,w0,wc,ts):
    a=2.0/ts; a2=a*a; w02=w0*w0
    a0=a2+2*wc*a+w02; a1=-2*a2+2*w02; a2c=a2-2*wc*a+w02
    return [Kp,Kr,wc,w0,2*Kr*wc*a/a0,-a1/a0,-a2c/a0,0.0,0.0]
def qup(c,e):
    b0e=c[4]*e; yr=b0e+c[7]
    c[7]=c[5]*yr+c[8]; c[8]=-b0e+c[6]*yr
    return c[0]*e+yr
def run(L,udc,sign,aw,ref_amp=6.0,T=1.0,ramp_ms=0.0):
    q1=qinit(KP,KR,W0,WC,TS); q3=[qinit(0,k,2*math.pi*f,WC,TS) for f,k in HC]
    i=0.0; m_prev=0.0; peak=0.0; mmax=0.0
    n=int(T*FS); sat=0
    for k in range(n):
        t=k*TS; us=AMP*math.sin(W0*t)
        ra=ref_amp
        if ramp_ms>0 and t<ramp_ms*1e-3: ra=ref_amp*t/(ramp_ms*1e-3)
        ref=ra*math.sin(W0*t)
        e=ref-i
        z1,z2=q1[7],q1[8]
        ui=qup(q1,e)+sum(qup(q,e) for q in q3)
        m=(us-ui)/udc
        if m>0.99: m=0.99
        if m<-0.99: m=-0.99
        if aw and abs(m)>=0.99:
            q1[7],q1[8]=z1,z2
            for q in q3: pass
        if abs(m)>=0.99: sat+=1
        vc=sign*m*udc
        i+=TS*(us-vc)/L
        peak=max(peak,abs(i)); mmax=max(mmax,abs(m))
    return peak,mmax,sat/n
for L in (2e-3,1e-3):
    for sign in (+1,-1):
        p,mm,s=run(L,57.0,sign,False)
        print("L=%.0fmH Vconv=%+dm*Udc : peak|i|=%.2f A  |m|max=%.2f  sat=%.0f%%"%(L*1e3,sign,p,mm,s*100))
