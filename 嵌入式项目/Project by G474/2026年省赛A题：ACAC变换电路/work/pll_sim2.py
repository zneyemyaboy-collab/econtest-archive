# Step 1: 开环验证 SOGI 两路输出的幅相 (与 pfc.c 的 discrete_2order_tf 逐行一致)
# Step 2: 闭环三种 theta 更新写法的锁相结果
import numpy as np

TS = 50e-6
FS = 1.0 / TS
W0 = 2 * np.pi * 50.0
AMP = 51.0

U = dict(gain=1.0, B0=0.010982881827120, B1=0.0, B2=-0.010982881827120,
         A1=-1.977790221205283, A2=0.978034236345759)
Q = dict(gain=1.0e-03, B0=0.08625935215831610, B1=0.1725187043166322, B2=0.08625935215831610,
         A1=-1.977790221205283, A2=0.978034236345759)


class Biquad:
    def __init__(self, co):
        self.co = co
        self.w = [0.0, 0.0, 0.0]

    def step(self, x):
        co = self.co
        self.w[0] = x - co['A1'] * self.w[1] - co['A2'] * self.w[2]
        y = co['gain'] * (co['B0'] * self.w[0] + co['B1'] * self.w[1] + co['B2'] * self.w[2])
        self.w[2] = self.w[1]
        self.w[1] = self.w[0]
        return y


# ---------- Step 1: 开环幅相 ----------
bu, bq = Biquad(U), Biquad(Q)
xs, us, qs = [], [], []
for k in range(int(0.4 * FS)):
    t = k * TS
    x = AMP * np.sin(W0 * t)
    xs.append(x); us.append(bu.step(x)); qs.append(bq.step(x))
xs, us, qs = map(np.array, (xs, us, qs))
seg = slice(int(0.3 * FS), int(0.4 * FS))
xr, ur, qr = xs[seg], us[seg], qs[seg]
print("[step1] open-loop SOGI @50Hz")
print("  |ac_u|/|x| = %.3f   |ac_q|/|x| = %.3f" % (np.abs(ur).max() / np.abs(xr).max(),
                                                    np.abs(qr).max() / np.abs(xr).max()))
# 与输入求相关: 同相分量 + 正交分量
c_u = 2 * np.mean(ur * xr) / (np.abs(xr).max() ** 2)
s_u = 2 * np.mean(ur * np.cos(W0 * np.arange(len(xr)) * TS)) / np.abs(xr).max()
# 用最小二乘拟合 ur = a*sin + b*cos
tt = np.arange(len(xr)) * TS
A = np.vstack([np.sin(W0 * tt), np.cos(W0 * tt)]).T
au, bu2 = np.linalg.lstsq(A, ur, rcond=None)[0]
aq, bq2 = np.linalg.lstsq(A, qr, rcond=None)[0]
print("  ac_u = %+.2f*sin + %+.2f*cos  -> phase %+.1f deg, amp %.2f" %
      (au, bu2, np.degrees(np.arctan2(bu2, au)), np.hypot(au, bu2)))
print("  ac_q = %+.2f*sin + %+.2f*cos  -> phase %+.1f deg, amp %.2f" %
      (aq, bq2, np.degrees(np.arctan2(bq2, aq)), np.hypot(aq, bq2)))

# ---------- Step 2: 闭环 ----------
def run(mode, t_end=0.8, dump=False):
    bu, bq = Biquad(U), Biquad(Q)
    theta = 0.0
    integ = 0.0
    n = int(t_end * FS)
    rec = []
    csum = 0.0; qabs = 0.0; fsum = 0.0; cnt = 0
    for k in range(n):
        t = k * TS
        x = AMP * np.sin(W0 * t)
        ac_u, ac_q = bu.step(x), bq.step(x)
        c, s = np.cos(theta), np.sin(theta)
        u_q = -ac_u * s + ac_q * c
        if mode == 'A':
            diff = -u_q; integ += diff * 0.006
            f = diff * 1.007 + integ
            theta -= (f + 0.5) * 2 * np.pi * TS
        elif mode == 'B':
            diff = -u_q; integ += diff * 0.006
            f = diff * 1.007 + integ
            theta -= (f + 50.0) * 2 * np.pi * TS
        elif mode == 'C':
            diff = u_q; integ += diff * 0.006
            f = diff * 1.007 + integ
            if 50 + f > 63: f = 13; integ = f - diff * 1.007
            elif 50 + f < 43: f = -7; integ = f - diff * 1.007
            theta += (50 + f) * 2 * np.pi * TS
        elif mode == 'D':   # +u_q 但 theta -=（方向相反）
            diff = u_q; integ += diff * 0.006
            f = diff * 1.007 + integ
            theta -= (f + 50.0) * 2 * np.pi * TS
        theta = theta % (2 * np.pi)
        c, s = np.cos(theta), np.sin(theta)
        if k > int(0.4 * FS):
            csum += c * np.sin(W0 * t); qabs += abs(u_q); fsum += f; cnt += 1
            if dump and k % 40 == 0 and k > int(0.7 * FS):
                rec.append((t, x, ac_u, u_q, theta, c))
    out = (csum / cnt, qabs / cnt, fsum / cnt)
    return out, rec

print("\n[step2] closed-loop PLL (0.8s, 统计 0.4~0.8s)")
print("  c = mean(cos_theta*sin(wt)) :  +0.5 同相 / 0 相差90 / -0.5 反相")
for m in ('A', 'B', 'C', 'D'):
    (c, q, f), _ = run(m)
    print("  mode %s : c=%+.3f  |u_q|=%.2fV  freq_dev=%+6.2fHz" % (m, c, q, f))
