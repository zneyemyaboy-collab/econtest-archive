# 用 pfc.c / pfc.h 里的真实系数复现 SOGI-PLL，对比三种 theta 更新写法
# 判据：锁相成功 => cos_theta 与输入电压同相（c≈+1）、u_q 均值≈0、theta 平均转速≈50Hz
import numpy as np

TS = 50e-6
FS = 1.0 / TS
W0 = 2 * np.pi * 50.0
AMP = 51.0            # 36Vrms 峰值
T = 0.6

U = dict(gain=1.0, B0=0.010982881827120, B1=0.0, B2=-0.010982881827120,
         A1=-1.977790221205283, A2=0.978034236345759)
Q = dict(gain=1.0e-03, B0=0.08625935215831610, B1=0.1725187043166322, B2=0.08625935215831610,
         A1=-1.977790221205283, A2=0.978034236345759)
KP, KI = 1.007, 0.006
FMIN, FMAX = 43.0, 63.0


def run(mode, t_end=T):
    w = [0.0, 0.0, 0.0]      # w0,w1,w2
    wq = [0.0, 0.0, 0.0]
    theta = 0.0
    integ = 0.0
    n = int(t_end * FS)
    csum = 0.0
    qsum = 0.0
    dsum = 0.0
    cnt = 0
    for k in range(n):
        t = k * TS
        x = AMP * np.sin(W0 * t)
        # discrete_2order_tf (直接 I 型，与 pfc.c 逐行一致)
        w[0] = x - U['A1'] * w[1] - U['A2'] * w[2]
        ac_u = U['gain'] * (U['B0'] * w[0] + U['B1'] * w[1] + U['B2'] * w[2])
        w[2] = w[1]; w[1] = w[0]
        wq[0] = x - Q['A1'] * wq[1] - Q['A2'] * wq[2]
        ac_q = Q['gain'] * (Q['B0'] * wq[0] + Q['B1'] * wq[1] + Q['B2'] * wq[2])
        wq[2] = wq[1]; wq[1] = wq[0]

        c, s = np.cos(theta), np.sin(theta)
        u_d = ac_u * c + ac_q * s
        u_q = -ac_u * s + ac_q * c

        if mode == 'A':                     # 仓库原版
            diff = 0.0 - u_q
            integ += diff * KI
            f = diff * KP + integ
            theta -= (f + 0.5) * 2 * np.pi * TS
        elif mode == 'B':                   # 我第一次的补丁
            diff = 0.0 - u_q
            integ += diff * KI
            f = diff * KP + integ
            theta -= (f + 50.0) * 2 * np.pi * TS
        else:                               # 现在的版本：+u_q、正向累加、43~63Hz 限幅
            diff = u_q
            integ += diff * KI
            f = diff * KP + integ
            if 50.0 + f > FMAX:
                f = FMAX - 50.0
                integ = f - diff * KP
            elif 50.0 + f < FMIN:
                f = FMIN - 50.0
                integ = f - diff * KP
            theta += (50.0 + f) * 2 * np.pi * TS

        theta = theta % (2 * np.pi)
        c, s = np.cos(theta), np.sin(theta)

        if k > int(0.3 * FS):               # 只看后半段（留给锁相收敛）
            csum += c * np.sin(W0 * t)
            qsum += abs(u_q)
            dsum += (50.0 + f) if mode == 'C' else 0.0
            cnt += 1
    return csum / cnt, qsum / cnt, (dsum / cnt if mode == 'C' else float('nan'))


print("模式  cos_theta·sin(wt)   |u_q|均值   等效频率")
for m, name in (('A', 'A 仓库原版 theta-=…+0.5f'), ('B', 'B theta-=…+50'), ('C', 'C theta+=…(现在)')):
    c, q, f = run(m)
    print(f"{name:28s} c={c:+.3f}   |u_q|={q:7.2f}V   f={f:6.2f}Hz")
