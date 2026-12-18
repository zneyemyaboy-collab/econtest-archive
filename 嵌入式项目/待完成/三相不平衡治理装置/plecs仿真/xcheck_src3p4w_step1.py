# -*- coding: utf-8 -*-
# 独立数值交叉校验（答案钥匙）：三相四线电压源逆变器·单相平均模型
# 拓扑（每相）：受控源 u_inv = m*Vhalf —— Rdcr —— Lf —— 输出节点 —(Rcd+Cf)— N，负载 R — N
# 控制（20kHz，与 PLECS CScript 逐行同构）：
#   uref = Vpk*sin(theta)
#   u_qpr = Kp*e + 谐振项(Tustin 离散)   e = uref - uo
#   m = (uref + u_qpr - rdamp*iL) / Vhalf, 限幅 ±0.95，一拍延迟后作用
import math

Vhalf = 40.0
Lf, Rdcr = 1e-3, 0.06
Cf, Rcd = 10e-6, 1.0      # 会被扫描覆盖
RDAMP = 0.6               # 虚拟电阻（扫描覆盖）
TSOFT = 0.1               # 软启动斜坡时间
f0 = 50.0
w0 = 2 * math.pi * f0
Urms = 24.0
Vpk = Urms * math.sqrt(2)
Tc = 1.0 / 20000.0      # 控制周期
dt = Tc / 10.0          # 植物积分步长 5us

class QPR:
    """与 PLECS CScript / 固件 PR.c 相同的 Tustin 离散谐振器"""
    def __init__(self, Kp, Kr, w0, wc, Ts):
        self.Kp = Kp
        a = 2.0 / Ts
        a2 = a * a
        w02 = w0 * w0
        b0 = 2.0 * Kr * wc * a
        A0 = a2 + 2.0 * wc * a + w02
        self.b0p = b0 / A0
        self.b2p = -b0 / A0
        self.a1p = (-2.0 * a2 + 2.0 * w02) / A0
        self.a2p = (a2 - 2.0 * wc * a + w02) / A0
        self.e1 = self.e2 = self.yr1 = self.yr2 = 0.0
    def update(self, e):
        yr = self.b0p * e + self.b2p * self.e2 - self.a1p * self.yr1 - self.a2p * self.yr2
        self.e2 = self.e1; self.e1 = e
        self.yr2 = self.yr1; self.yr1 = yr
        return self.Kp * e + yr

def plant_deriv(iL, uC, u_inv, R):
    # 输出节点电压：uo = (uC + Rcd*iL_into_C ...) 联立求解
    # iC = iL - uo/R;  uo = uC + Rcd*iC  =>  uo = (uC + Rcd*iL) / (1 + Rcd/R)
    uo = (uC + Rcd * iL) / (1.0 + Rcd / R)
    iC = iL - uo / R
    diL = (u_inv - Rdcr * iL - uo) / Lf
    duC = iC / Cf
    return diL, duC, uo

def run(R, Kp, Kr, wc, closed=True, T=1.0, Rstep=None, tstep=0.5):
    """返回 (末 0.2s 的 uo RMS, 峰值 m, 1 周期滑动 RMS 轨迹)"""
    q = QPR(Kp, Kr, w0, wc, Tc)
    iL = uC = 0.0
    theta = 0.0
    m_cmd = 0.0          # 一拍延迟：本周期用上一拍算出的 m
    t = 0.0
    n = int(round(T / dt))
    per_ctrl = int(round(Tc / dt))
    acc = 0.0; cnt = 0
    m_max = 0.0
    # 1 周期滑动 RMS（按控制节拍记录 uo）
    buf = []
    Nwin = int(round((1.0 / f0) / Tc))
    rms_traj = []   # (t, rms1cyc)
    for k in range(n):
        Rnow = R if (Rstep is None or t < tstep) else Rstep
        if k % per_ctrl == 0:
            uo_s = (uC + Rcd * iL) / (1.0 + Rcd / Rnow)
            ramp = min(1.0, t / TSOFT)          # 软启动：幅值 0→1 线性爬升
            uref = ramp * Vpk * math.sin(theta)
            if closed:
                u_fb = q.update(uref - uo_s)
                m_new = (uref + u_fb - RDAMP * iL) / Vhalf
            else:
                m_new = uref / Vhalf
            m_new = max(-0.95, min(0.95, m_new))
            m_cmd_apply = m_cmd     # 上一拍的输出
            m_cmd = m_new
            theta += w0 * Tc
            if t > 0.3:             # 软启动与谐振器收敛之后再统计调制度
                m_max = max(m_max, abs(m_new))
            buf.append(uo_s)
            if len(buf) > Nwin:
                buf.pop(0)
                rms_traj.append((t, math.sqrt(sum(x * x for x in buf) / Nwin)))
        u_inv = m_cmd_apply * Vhalf
        # RK4
        k1 = plant_deriv(iL, uC, u_inv, Rnow)
        k2 = plant_deriv(iL + 0.5 * dt * k1[0], uC + 0.5 * dt * k1[1], u_inv, Rnow)
        k3 = plant_deriv(iL + 0.5 * dt * k2[0], uC + 0.5 * dt * k2[1], u_inv, Rnow)
        k4 = plant_deriv(iL + dt * k3[0], uC + dt * k3[1], u_inv, Rnow)
        iL += dt / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0])
        uC += dt / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])
        t += dt
        if t > T - 0.2:
            uo = (uC + Rcd * iL) / (1.0 + Rcd / Rnow)
            acc += uo * uo; cnt += 1
    return math.sqrt(acc / cnt), m_max, rms_traj

def phasor_ff(R):
    """开环（纯前馈）稳态 RMS 的解析相量解——校验数值仿真本身"""
    jw = 1j * w0
    Zc = Rcd + 1.0 / (jw * Cf)
    Zpar = Zc * R / (Zc + R)
    H = Zpar / (Zpar + Rdcr + jw * Lf)
    return Urms * abs(H)

print("=== 1) 开环（纯前馈）droop：数值仿真 vs 解析相量（自校验） ===")
for R in [8.0, 12.0, 24.0, 1e9]:
    rms, mm, _ = run(R, 0, 0, 0, closed=False)
    print(f"  R={R:>8.0f}Ω  仿真 {rms:7.4f} V   解析 {phasor_ff(R):7.4f} V   差 {abs(rms-phasor_ff(R))/24*100:.3f}%")

print("\n=== 2) 阻尼与增益联合扫描（R=8Ω 与 空载 两个极端都要稳定） ===")
import itertools
best = []
for Cf_s, Rcd_s, rd, Kp, Kr in itertools.product(
        [10e-6, 20e-6], [1.0, 2.2, 4.7], [0.0, 0.6, 1.5],
        [0.1, 0.2, 0.5], [200.0, 500.0]):
    Cf = Cf_s; Rcd = Rcd_s; RDAMP = rd
    globals()['Cf'], globals()['Rcd'], globals()['RDAMP'] = Cf_s, Rcd_s, rd
    wc = 6.2832
    ok = True; res = []
    for R in [8.0, 1e9]:
        rms, mm, _ = run(R, Kp, Kr, wc)
        res.append((rms, mm))
        if not (23.9 < rms < 24.1) or mm >= 0.93:
            ok = False
    if ok:
        best.append((Cf_s, Rcd_s, rd, Kp, Kr, res))
        print(f"  OK Cf={Cf_s*1e6:.0f}u Rcd={Rcd_s} rdamp={rd} Kp={Kp} Kr={Kr}  "
              f"R8: {res[0][0]:8.4f}V m={res[0][1]:.3f} | 空载: {res[1][0]:8.4f}V m={res[1][1]:.3f}")
if not best:
    print("  （无组合通过——需要进一步加阻尼）")

print("\n=== 3) 最终参数答案钥匙：Cf=10u Rcd=4.7 rdamp=0.6 Kp=0.2 Kr=200 wc=2pi ===")
globals()['Cf'], globals()['Rcd'], globals()['RDAMP'] = 10e-6, 4.7, 0.6
KP, KR, WC = 0.2, 200.0, 6.2832
for R, name in [(8.0, "A相 8Ω(3A)"), (12.0, "B相 12Ω(2A)"), (24.0, "C相 24Ω(1A)"), (1e9, "空载")]:
    rms, mm, _ = run(R, KP, KR, WC, T=1.5)
    print(f"  闭环 {name:<12} RMS={rms:8.4f} V  (m_max={mm:.3f})")
for R, name in [(8.0, "A相"), (12.0, "B相"), (24.0, "C相"), (1e9, "空载")]:
    rms, mm, _ = run(R, 0, 0, 0, closed=False, T=1.5)
    print(f"  开环 {name:<12} RMS={rms:8.4f} V")

# 负载阶跃：B 相 12Ω → 空载 @0.5s，1 周期滑动 RMS 回到 24V±0.5% 的时间
rms, mm, traj = run(12.0, KP, KR, WC, T=1.2, Rstep=1e9, tstep=0.5)
t_rec = None
for tt, rr in traj:
    if tt <= 0.5 + 0.02:
        continue
    if abs(rr - 24.0) / 24.0 > 0.005:
        t_rec = tt
recover = (t_rec - 0.5) if t_rec else 0.0
print(f"  阶跃 12Ω→空载@0.5s：末态 RMS={rms:8.4f} V，滑动 RMS 最后越出 ±0.5% 的时刻-0.5s = {recover*1000:.1f} ms")

# 幅值方向校验：U_rms 24 → 12，输出应跟随减半
globals()['Vpk'] = 12.0 * math.sqrt(2)
rms, _, _ = run(8.0, KP, KR, WC, T=1.0)
print(f"  方向校验 U_rms=12：R8 闭环 RMS={rms:8.4f} V（应≈12）")
globals()['Vpk'] = 24.0 * math.sqrt(2)
