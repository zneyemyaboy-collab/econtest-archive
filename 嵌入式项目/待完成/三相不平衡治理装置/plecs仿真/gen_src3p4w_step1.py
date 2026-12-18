# -*- coding: utf-8 -*-
"""
生成器：三相四线制独立电压源逆变器（题目第一步——"模拟三相源"单独验证模型）
输出文件：src3p4w_step1.plecs（模型名 src3p4w_step1，ASCII，便于 XML-RPC 脚本化运行）

拓扑：80V 直流母线 → 三半桥（MOSFET×6，20kHz SPWM）→ Lf 1mH（含 DCR 0.06Ω）→ 输出节点
      输出节点 —(Rcd 4.7Ω + Cf 10µF)→ N（分裂电容 2×4700µF 中点）；负载 8/12/24Ω 接相-N
控制：每相独立 QPR 电压闭环（Tustin 离散，与固件 PR.c 同构）+ 基准前馈 + 虚拟电阻阻尼
      m = ( uref + QPR(uref−uo) − rdamp·iL ) / (Vbus/2)，限幅 ±0.95，软启动 0.1s
验证：数值答案钥匙见 xcheck_src3p4w_step1.py——闭环各工况 24.00V±0.05%，开环 droop 23.83~24.02V
布局：按用户 GUI 手绘风格（5px 网格、共 y 基线、就地 Goto/From、负载/阻尼垂直栈、
      监控簇右上、控制链下方），几何 QA 三关（正交/图元重叠/穿越）通过后交付。
用法：python gen_src3p4w_step1.py   （改参数后重新生成，勿手改 .plecs）
"""
import base64, io, os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "src3p4w_step1.plecs")

buf = io.StringIO()

def w(s=""):
    buf.write(s + "\n")

def qwrap(prefix, text, width=68):
    """长字符串按 PLECS 折行格式输出；避免在反斜杠转义中间断行。"""
    chunks = []
    i = 0
    while i < len(text):
        j = min(i + width, len(text))
        k = j
        nb = 0
        while k > i and text[k - 1] == "\\":
            nb += 1
            k -= 1
        if nb % 2 == 1:
            j -= 1
        chunks.append(text[i:j])
        i = j
    if not chunks:
        chunks = [""]
    w(f'{prefix}"{chunks[0]}"')
    for c in chunks[1:]:
        w(f'"{c}"')

def b64_param(var, text):
    enc = base64.b64encode(text.encode("utf-8")).decode("ascii")
    chunks = [enc[i:i + 60] for i in range(0, len(enc), 60)]
    w("      Parameter {")
    w(f'        Variable      "{var}"')
    w(f'        Value         base64 "{chunks[0]}"')
    for c in chunks[1:]:
        w(f'"{c}"')
    w("        Show          off")
    w("      }")

def param(var, val, show="off"):
    w("      Parameter {")
    w(f'        Variable      "{var}"')
    w(f'        Value         "{val}"')
    w(f"        Show          {show}")
    w("      }")

def comp(ctype, name, pos, params=(), direction="up", flipped="off", show="on",
         label="south"):
    w("    Component {")
    w(f"      Type          {ctype}")
    w(f'      Name          "{name}"')
    w(f"      Show          {show}")
    w(f"      Position      [{pos[0]}, {pos[1]}]")
    w(f"      Direction     {direction}")
    w(f"      Flipped       {flipped}")
    w(f"      LabelPosition {label}")
    for v, val in params:
        param(v, val)
    w("    }")

def _pts_str(pts):
    return "; ".join(f"{p[0]}, {p[1]}" for p in pts)

def conn(kind, src, srcT, dsts, points=None):
    """dsts: [(dst, dstT, [branch_points]|None), ...]。
    单目标：无 points 直连，有 points 用 `Points [..;..]` + 直连 DstComponent；
    多目标：Src + Points 锚点 + Branch 结构（每支一行分号合并的 Points）。"""
    w("    Connection {")
    w(f"      Type          {kind}")
    w(f'      SrcComponent  "{src}"')
    w(f"      SrcTerminal   {srcT}")
    if len(dsts) == 1:
        d, t, bp = dsts[0]
        allp = ([points] if points else []) + (bp or [])
        if allp:
            w(f"      Points        [{_pts_str(allp)}]")
        w(f'      DstComponent  "{d}"')
        w(f"      DstTerminal   {t}")
    else:
        assert points is not None, f"多分支连接需要 Points 锚点: {src}"
        w(f"      Points        [{points[0]}, {points[1]}]")
        for d, t, bp in dsts:
            w("      Branch {")
            if bp:
                w(f"        Points        [{_pts_str(bp)}]")
            w(f'        DstComponent  "{d}"')
            w(f"        DstTerminal   {t}")
            w("      }")
    w("    }")

def wire(src, srcT, dst, dstT):
    conn("Wire", src, srcT, [(dst, dstT, None)])

def sig(src, srcT, dst, dstT, pts=None):
    if pts:
        conn("Signal", src, srcT, [(dst, dstT, pts[1:])], points=pts[0])
    else:
        conn("Signal", src, srcT, [(dst, dstT, None)])

def goto(name, tag, pos, direction="right"):
    comp("Goto", name, pos, [("Tag", tag), ("Visibility", "1")], show="off",
         direction=direction)

def from_blk(name, tag, pos, direction="right"):
    comp("From", name, pos, [("Tag", tag), ("Visibility", "1")], show="off",
         direction=direction)

def rms_blk(name, pos):
    w("    Component {")
    w("      Type          Reference")
    w('      SrcComponent  "Components/Control/Filters/RMS Value"')
    w(f'      Name          "{name}"')
    w("      Show          on")
    w(f"      Position      [{pos[0]}, {pos[1]}]")
    w("      Direction     up")
    w("      Flipped       off")
    w("      LabelPosition south")
    w("      Frame         [-15, -15; 15, 15]")
    for v, val in [("x0", "0"), ("ts", "0"), ("fs", "f0")]:
        param(v, val)
    w("      Terminal {")
    w("        Type          Input")
    w("        Position      [-15, 0]")
    w("        Direction     left")
    w("      }")
    w("      Terminal {")
    w("        Type          Output")
    w("        Position      [19, 0]")
    w("        Direction     right")
    w("      }")
    w("    }")

def display(name, pos):
    w("    Component {")
    w("      Type          Display")
    w(f'      Name          "{name}"')
    w("      Show          on")
    w(f"      Position      [{pos[0]}, {pos[1]}]")
    w("      Direction     up")
    w("      Flipped       off")
    w("      LabelPosition south")
    w("      Frame         [-31, -11; 31, 11]")
    param("Notation", "1")
    param("Precision", "4")
    w("    }")

# ---------- CScript 代码（中文注释，base64 存储保证编码安全） ----------
DECLARATIONS = r"""#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979f
#endif

// 三相四线电压源：QPR 电压控制器（Tustin 离散谐振器，与固件 PR.c 同构）
typedef struct {
    float Kp, Kr, w0, wc, Ts;
    float b0p, b2p, a1p, a2p;   // 双线性变换后的二阶谐振器系数
    float e1, e2, yr1, yr2;     // 误差与谐振输出历史
} QPRController;

static QPRController QPR_ua, QPR_ub, QPR_uc;
static int   qpr_inited = 0;
static float theta = 0.0f;   // 内部振荡器相位——独立源自己定频率，无需锁相环
static float t_run = 0.0f;   // 运行时间，用于软启动斜坡

static void QPR_Init(QPRController *c, float Kp, float Kr, float w0,
                     float wc, float Ts)
{
    c->Kp = Kp; c->Kr = Kr; c->w0 = w0; c->wc = wc; c->Ts = Ts;
    float a   = 2.0f / Ts;
    float a2  = a * a;
    float w02 = w0 * w0;
    float b0  = 2.0f * Kr * wc * a;
    float A0  = a2 + 2.0f * wc * a + w02;
    c->b0p = b0 / A0;
    c->b2p = -b0 / A0;
    c->a1p = (-2.0f * a2 + 2.0f * w02) / A0;
    c->a2p = (a2 - 2.0f * wc * a + w02) / A0;
    c->e1 = c->e2 = c->yr1 = c->yr2 = 0.0f;
}

// 单相 QPR 更新：ref 为电压基准，fdb 为输出电压反馈
static float QPR_Update(QPRController *c, float ref, float fdb)
{
    float e  = ref - fdb;
    float yr = c->b0p * e + c->b2p * c->e2 - c->a1p * c->yr1 - c->a2p * c->yr2;
    c->e2 = c->e1;  c->e1 = e;
    c->yr2 = c->yr1; c->yr1 = yr;
    return c->Kp * e + yr;
}
"""

OUTPUTFCN = r"""// 输入：0~2 输出相电压 ua/ub/uc；3~5 逆变器侧电感电流 ia/ib/ic；6 母线电压；
//       7 Vpk；8 w0；9 Kp；10 Kr；11 wc；12 rdamp；13 enable；14 Tsoft
float ua = InputSignal(0,0);
float ub = InputSignal(0,1);
float uc = InputSignal(0,2);
float ia = InputSignal(0,3);
float ib = InputSignal(0,4);
float ic = InputSignal(0,5);
float vbus = InputSignal(0,6);
float Vpk_p  = InputSignal(0,7);
float w0_p   = InputSignal(0,8);
float kp     = InputSignal(0,9);
float kr     = InputSignal(0,10);
float wcp    = InputSignal(0,11);
float rdamp  = InputSignal(0,12);
float enable = InputSignal(0,13);
float tsoft  = InputSignal(0,14);

float Ts = 1.0f / 20000.0f;   // 与本模块采样周期 Tsc 一致

if (!qpr_inited) {
    QPR_Init(&QPR_ua, kp, kr, w0_p, wcp, Ts);
    QPR_Init(&QPR_ub, kp, kr, w0_p, wcp, Ts);
    QPR_Init(&QPR_uc, kp, kr, w0_p, wcp, Ts);
    qpr_inited = 1;
}

float vhalf = 0.5f * vbus;
if (vhalf < 10.0f) vhalf = 40.0f;   // 母线未建立时的保护值

// 软启动：基准幅值线性爬升，抑制谐振器学习期的过冲
float ramp = (t_run < tsoft) ? (t_run / tsoft) : 1.0f;
float amp  = ramp * Vpk_p;

float ra = amp * sinf(theta);
float rb = amp * sinf(theta - 2.0f * M_PI / 3.0f);
float rc = amp * sinf(theta + 2.0f * M_PI / 3.0f);

float m_a, m_b, m_c;
if (enable > 0.5f) {
    // 闭环：基准前馈 + QPR 电压闭环 + 虚拟电阻有源阻尼
    m_a = (ra + QPR_Update(&QPR_ua, ra, ua) - rdamp * ia) / vhalf;
    m_b = (rb + QPR_Update(&QPR_ub, rb, ub) - rdamp * ib) / vhalf;
    m_c = (rc + QPR_Update(&QPR_uc, rc, uc) - rdamp * ic) / vhalf;
} else {
    // 开环对照：纯前馈，用于 droop 对比验证
    m_a = ra / vhalf;
    m_b = rb / vhalf;
    m_c = rc / vhalf;
}

if (m_a >  0.95f) m_a =  0.95f;
if (m_a < -0.95f) m_a = -0.95f;
if (m_b >  0.95f) m_b =  0.95f;
if (m_b < -0.95f) m_b = -0.95f;
if (m_c >  0.95f) m_c =  0.95f;
if (m_c < -0.95f) m_c = -0.95f;

theta += w0_p * Ts;
if (theta > 2.0f * (float)M_PI) theta -= 2.0f * (float)M_PI;
t_run += Ts;

OutputSignal(0,0) = 0.5f * (m_a + 1.0f);
OutputSignal(0,1) = 0.5f * (m_b + 1.0f);
OutputSignal(0,2) = 0.5f * (m_c + 1.0f);
"""

INIT_CMDS = (
    "U_rms = 24;\\nf0 = 50;\\nw0 = 2*pi*f0;\\nVpk = U_rms*sqrt(2);\\n"
    "Vbus = 80;\\nCdc_half = 4700e-6;\\nRbal = 10000;\\nRsdc = 0.02;\\n"
    "Lf = 1e-3;\\nRdcr = 0.06;\\nCf = 10e-6;\\nRcd = 4.7;\\n"
    "R_La = 8;\\nR_Lb = 12;\\nR_Lc = 24;\\n"
    "fsw = 20000;\\nTsc = 1/20000;\\n"
    "SrcKp = 0.2;\\nSrcKr = 200;\\nSrcWc = 2*pi;\\nSrcRdamp = 0.6;\\n"
    "SrcEnable = 1;\\nTsoft = 0.1;\\n"
    "LoadStepTime = 0.5;\\nBCLoadAfter = 0;\\n"
)

# ---------- 文件头 ----------
w("Plecs {")
w('  Name          "src3p4w_step1"')
w('  Version       "4.8"')
w('  CircuitModel  "ContStateSpace"')
w('  StartTime     "0.0"')
w('  TimeSpan      "1.5"')
w('  Timeout       ""')
w('  Solver        "auto"')
w('  MaxStep       "1e-3"')
w('  InitStep      "-1"')
w('  FixedStep     "1e-3"')
w('  Refine        "1"')
w('  ZCStepSize    "1e-9"')
w('  RelTol        "1e-3"')
w('  AbsTol        "-1"')
w('  TurnOnThreshold "0"')
w('  NonIdealSwitchResistance "1"')
w('  SyncFixedStepTasks "2"')
w('  UseSingleCommonBaseRate "2"')
w('  LossVariableLimitExceededMsg "3"')
w('  NegativeSwitchLossMsg "3"')
w('  DivisionByZeroMsg "3"')
w('  DatatypeOverflowMsg "2"')
w('  DatatypeInheritanceConflictMsg "1"')
w('  ContSampleTimeConflictMsg "1"')
w('  StiffnessDetectionMsg "2"')
w('  MaxConsecutiveZCs "0"')
w('  AlgebraicLoopWithStateMachineMsg "3"')
w('  AssertionAction "1"')
w('  FixedPointDatatypeOverride "1"')
qwrap("  InitializationCommands ", INIT_CMDS)
w('  InitialState  "1"')
w('  SystemState   ""')
w('  TaskingMode   "1"')
w('  TaskConfigurations ""')
w('  CodeGenParameterInlining "2"')
w('  CodeGenFloatingPointFormat "2"')
w('  CodeGenAbsTimeUsageMsg "3"')
w('  CodeGenBaseName ""')
w('  CodeGenOutputDir ""')
w('  CodeGenExtraOpts ""')
w('  CodeGenTarget "Generic"')
w('  CodeGenTargetSettings ""')
w('  ExtendedMatrixPrecision "1"')
w('  MatrixSignificanceCheck "2"')
w('  RemoveUnusedStateSpaceOutputs "1"')
w('  EnableStateSpaceSplitting "2"')
w('  DisplayStateSpaceSplitting "1"')
w('  DiscretizationMethod "2"')
w('  ExternalModeSettings ""')
w('  AlgebraicLoopMethod "1"')
w('  AlgebraicLoopTolerance "1e-6"')
w('  ScriptsDialogGeometry ""')
w('  ScriptsDialogSplitterPos "0"')
# 模型级 Output 端子声明——缺少它顶层 Output 端口不导出数据（XML-RPC 返回空）
w("  Terminal {")
w("    Type          Output")
w('    Index         "1"')
w("  }")
w("  Schematic {")
w("    Location      [80, 80; 2100, 1250]")
w("    ZoomFactor    1")
w("    SliderPosition [0, 0]")
w("    ShowBrowser   off")
w("    BrowserWidth  100")

# ============================================================
# 布局常量（5px 网格）
# ============================================================
Y_P, Y_NEG, Y_M, Y_NBUS = 105, 480, 345, 645       # 正轨 / 负轨 / 中点引出 / N 母线
ROW = {"A": 220, "B": 295, "C": 375}               # 三相行基线
LEG = {"A": 520, "B": 655, "C": 790}               # 桥臂列
LCOL = {"A": 1240, "B": 1330, "C": 1420}           # 负载垂直栈列
DCOL = {"A": 1520, "B": 1565, "C": 1610}           # RC 阻尼垂直栈列
X_MDROP = 1655                                     # 中点引出下落列

# ---------- 功率级元件 ----------
comp("Resistor", "Rsdc", (140, 160), [("R", "Rsdc")], direction="down",
     label="west")
comp("DCVoltageSource", "Vdc", (140, 295), [("V", "Vbus")], direction="down",
     flipped="on", label="west")
comp("Capacitor", "CdcP", (215, 170), [("C", "Cdc_half"), ("v_init", "Vbus/2")],
     direction="down", flipped="on", label="west")
comp("Capacitor", "CdcN", (215, 390), [("C", "Cdc_half"), ("v_init", "Vbus/2")],
     direction="down", flipped="on", label="west")
comp("Resistor", "RbalP", (275, 170), [("R", "Rbal")], direction="up",
     label="east")
comp("Resistor", "RbalN", (275, 390), [("R", "Rbal")], direction="up",
     label="east")
comp("Voltmeter", "Vbus_m", (340, 295), direction="up", label="west")
comp("Voltmeter", "Vmid_m", (390, 390), direction="up", label="west")
for ph in "ABC":
    x = LEG[ph]
    comp("MosfetWithDiode", f"FET_{ph}H", (x, 165),
         [("Ron", "0"), ("s_init", "0"), ("thermal", ""), ("Rth", "0"),
          ("T_init", "0")], direction="up", label="east")
    comp("MosfetWithDiode", f"FET_{ph}L", (x, 415),
         [("Ron", "0"), ("s_init", "0"), ("thermal", ""), ("Rth", "0"),
          ("T_init", "0")], direction="up", label="east")
    from_blk(f"F_g{ph}H", f"g{ph}H", (x - 45, 165))
    from_blk(f"F_g{ph}L", f"g{ph}L", (x - 45, 415))
# 相行滤波链：桥臂 → 电流表 → Lf → DCR → 输出节点
AMI = {"A": "ia", "B": "ib", "C": "ic"}
for ph in "ABC":
    y = ROW[ph]
    comp("Ammeter", AMI[ph], (860, y), direction="left", label="north")
    # C 相的 Goto 上移避开 y=345 的中点引出线（走线跨线属正常交叉）
    goto(f"G_{AMI[ph]}", AMI[ph], (905, y - 30 if ph != "C" else 330))
    comp("Inductor", f"Lf_{ph}", (935, y), [("L", "Lf"), ("i_init", "0")],
         direction="left", label="north")
    comp("Resistor", f"Rdcr_{ph}", (1010, y), [("R", "Rdcr")], direction="left",
         label="north")
# 相电压表（错落布置，就地 Goto）
comp("Voltmeter", "ua", (1105, 255), direction="up", label="west")
goto("G_ua", "ua", (1165, 255))
comp("Voltmeter", "ub", (1140, 325), direction="up", label="west")
goto("G_ub", "ub", (1200, 325))
comp("Voltmeter", "uc", (1160, 415), direction="up", label="west")
goto("G_uc", "uc", (1185, 460), direction="down")
# 负载垂直栈：A 相直连；B/C 相经 Switch（甩载）
comp("Ammeter", "iLa", (LCOL["A"], 500), direction="up", label="west")
goto("G_iLa", "iLa", (LCOL["A"] + 50, 520), direction="down")
comp("Resistor", "RL_A", (LCOL["A"], 575), [("R", "R_La")], direction="down",
     label="west")
for ph, rvar in (("B", "R_Lb"), ("C", "R_Lc")):
    x = LCOL[ph]
    from_blk(f"F_sld{ph}", "sld", (x - 50, 405), direction="down")
    comp("Switch", f"SW_{ph}", (x, 420),
         [("s_init", "1"), ("SwitchModel", "1"), ("f_grid", "0")],
         direction="down", label="east")
    comp("Ammeter", f"iL{ph.lower()}", (x, 500), direction="up", label="west")
    goto(f"G_iL{ph.lower()}", f"iL{ph.lower()}", (x + 50, 520), direction="down")
    comp("Resistor", f"RL_{ph}", (x, 575), [("R", rvar)], direction="down",
         label="west")
# 中线电流表（N 母线内，信号朝下）
comp("Ammeter", "iN", (1470, Y_NBUS), direction="right", label="north")
goto("G_iN", "iN", (1515, 660))
# RC 阻尼垂直栈（R 上 C 下，栈底接 N）
for ph in "ABC":
    x = DCOL[ph]
    comp("Resistor", f"Rcd_{ph}", (x, 490), [("R", "Rcd")], direction="up",
         label="west")
    comp("Capacitor", f"Cf_{ph}", (x, 560), [("C", "Cf"), ("v_init", "0")],
         direction="up", label="west")
# 母线/中点电压 Goto
goto("G_Vbus", "Vbus", (400, 295))
goto("G_Vmid", "Vmid", (450, 390))
# 甩载指令
comp("Step", "StepLoad", (1180, 740),
     [("Time", "LoadStepTime"), ("Before", "1"), ("After", "BCLoadAfter"),
      ("DataType", "10")], direction="right", show="off")
goto("G_sld", "sld", (1250, 740))

# ---------- 控制链（共基线 y=930） ----------
CTL_SRC = ([("F_ua", "ua"), ("F_ub", "ub"), ("F_uc", "uc"), ("F_ia", "ia"),
            ("F_ib", "ib"), ("F_ic", "ic"), ("F_Vbus", "Vbus")],
           [("K_Vpk", "Vpk"), ("K_w0", "w0"), ("K_Kp", "SrcKp"),
            ("K_Kr", "SrcKr"), ("K_wc", "SrcWc"), ("K_rdamp", "SrcRdamp"),
            ("K_en", "SrcEnable"), ("K_tsoft", "Tsoft")])
for i, (nm, tag) in enumerate(CTL_SRC[0]):
    from_blk(nm, tag, (95, 800 + 20 * i))
for i, (nm, val) in enumerate(CTL_SRC[1]):
    comp("Constant", nm, (95, 945 + 20 * i), [("Value", val), ("DataType", "10")],
         direction="right", show="off")
comp("SignalMux", "MuxCtl", (260, 930), [("Width", "15")], direction="right",
     show="off")
w("    Component {")
w("      Type          CScript")
w('      Name          "Src_QPR_Ctrl"')
w("      Show          on")
w("      Position      [350, 930]")
w("      Direction     up")
w("      Flipped       off")
w("      LabelPosition south")
param("DialogGeometry", "")
param("NumInputs", "15")
param("NumOutputs", "3")
param("NumContStates", "0")
param("NumDiscStates", "0")
param("NumZCSignals", "0")
param("DirectFeedthrough", "1")
param("Ts", "Tsc")
param("TerminalBasedSampleTimes", "1")
param("Parameters", "")
param("LangStandard", "2")
param("GnuExtensions", "1")
param("RuntimeCheck", "2")
param("HighlightLevel", "0")
b64_param("Declarations", DECLARATIONS)
param("StartFcn", "")
b64_param("OutputFcn", OUTPUTFCN)
param("UpdateFcn", "")
param("DerivativeFcn", "")
param("TerminateFcn", "")
param("StoreCustomStateFcn", "")
param("RestoreCustomStateFcn", "")
w("    }")
comp("SignalDemux", "DemuxD", (455, 930), [("Width", "3")], direction="right",
     show="off")
# PWM：三角波 + 每桥臂两只比较器（高侧 duty>tri，低侧 tri>duty，天然互补）
comp("TriangleGenerator", "Tri", (560, 1145),
     [("Min", "0"), ("Max", "1.0"), ("f", "fsw"), ("DutyCycle", "0.5"),
      ("Delay", "0")], direction="right", show="on", label="south")
CMPY = {"A": (860, 905), "B": (950, 995), "C": (1040, 1085)}
for ph in "ABC":
    yh, yl = CMPY[ph]
    comp("RelationalOperator", f"CmpH_{ph}", (690, yh), [("Operator", "5")],
         direction="right", show="off")
    goto(f"G_g{ph}H", f"g{ph}H", (760, yh))
    comp("RelationalOperator", f"CmpL_{ph}", (690, yl), [("Operator", "5")],
         direction="right", show="off")
    goto(f"G_g{ph}L", f"g{ph}L", (760, yl))

# ---------- 监控簇（右上：From → RMS → Display，直流量跳过 RMS） ----------
MONI = [("mUa", "ua", "Disp_Ua", "rUa", 105), ("mUb", "ub", "Disp_Ub", "rUb", 155),
        ("mUc", "uc", "Disp_Uc", "rUc", 205),
        ("miLa", "iLa", "Disp_iLa", "riLa", 255),
        ("miLb", "iLb", "Disp_iLb", "riLb", 305),
        ("miLc", "iLc", "Disp_iLc", "riLc", 355)]
for nm, tag, disp, rtag, y in MONI:
    from_blk(f"F_{nm}", tag, (1720, y))
    rms_blk(f"RMS_{nm[1:]}", (1800, y))
    display(disp, (1910, y))
    goto(f"G_{rtag}", rtag, (1850, y - 25))
from_blk("F_dVbus", "Vbus", (1720, 405))
display("Disp_Vbus", (1910, 405))
from_blk("F_dVmid", "Vmid", (1720, 455))
display("Disp_Vmid", (1910, 455))

# ---------- 示波器簇 ----------
SCV = [("FS_ua", "ua", 495), ("FS_ub", "ub", 515), ("FS_uc", "uc", 535)]
SCI = [("FS_iLa", "iLa", 555), ("FS_iLb", "iLb", 575), ("FS_iLc", "iLc", 595),
       ("FS_iN", "iN", 615)]
for nm, tag, y in SCV + SCI:
    from_blk(nm, tag, (1740, y))
comp("SignalMux", "MuxScV", (1870, 515), [("Width", "3")], direction="right",
     show="off")
comp("SignalMux", "MuxScI", (1870, 565), [("Width", "4")], direction="right",
     show="off")
w("""    Component {
      Type          Scope
      Name          "Scope"
      Show          on
      Position      [1950, 540]
      Direction     up
      Flipped       off
      LabelPosition south
      Location      [0, 26; 1536, 946]
      State         "AAAA/wAAAAD9AAAAAgAAAAEAAADhAAADGvwCAAAAA/sAAAAQAFoAbwBvA"
"G0AQQByAGUAYQAAAAAA/////wAAAG4A////+wAAABQAUwBhAHYAZQBkAFYAaQBlAHcAcwAAAAA4AA"
"ADGgAAAH4A////+wAAAAwAVAByAGEAYwBlAHMAAAAAAP////8AAAB+AP///wAAAAMAAAeAAAAAq/w"
"BAAAAAfsAAAAUAEQAYQB0AGEAVwBpAGQAZwBlAHQAAAAAAAAAB4AAAABfAP///wAAB4AAAARfAAAA"
"BAAAAAQAAAAIAAAACPwAAAABAAAAAgAAAAEAAAAOAFQAbwBvAGwAQgBhAHIBAAAAAP////8AAAAAA"
"AAAAA=="
      SavedViews    "AAAAAgAAAAEAAAAYAFMAYQB2AGUAZAAgAHYAaQBlAHcAIAAxAAAAAAAAA"
"AA/8AAAAAAAAAAAAAIAf/gAAAAAAAB/+AAAAAAAAAB/+AAAAAAAAH/4AAAAAAAAAT/VVZs9B8hMP+"
"VVMmF8G9sA"
      HeaderState   "AAAA/wAAAAAAAAABAAAAAQAAAAAAAAAAAAAAAAAAAAAL/gMAAAAJAAAAA"
"gAAAMgAAAABAAAAyAAAAAkAAADIAAAACAAAAMgAAAAHAAAAyAAAAAYAAADIAAAABQAAAMgAAAAEAA"
"AAyAAAAAMAAADIAAAAxwAAAAsBAAABAAAAAAAAAAAAAAAAff////8AAACBAAAAAAAAAAsAAACqAAA"
"AAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAA"
"AAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAA"
"AAdAAAAAQAAAAAAAAPoAAAAAB0="
      PlotPalettes  "AAAAAQAAAAEAAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAQAAA"
"AEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA="
      Axes          "2"
      TimeRange     "0"
      ScrollingMode "1"
      SingleTimeAxis "1"
      Open          "0"
      Ts            "-1"
      SampleLimit   "0"
      XAxisLabel    ""
      ShowLegend    "1"
      Axis {
        Name          "u_abc"
        AutoScale     1
        MinValue      0
        MaxValue      1
        Signals       {}
        SignalTypes   [ ]
        Untangle      0
        KeepBaseline  off
        BaselineValue 0
      }
      Axis {
        Name          "iL_abc iN"
        AutoScale     1
        MinValue      0
        MaxValue      1
        Signals       {}
        SignalTypes   [ ]
        Untangle      0
        KeepBaseline  off
        BaselineValue 0
      }
      Fourier {
        SingleXAxis       on
        AxisLabel         "Frequency"
        Scaling           0
        PhaseDisplay      0
        ShowFourierLegend off
        Axis {
          Name          ""
          AutoScale     1
          MinValue      0
          MaxValue      1
          Signals       {}
          Untangle      0
          KeepBaseline  off
          BaselineValue 0
        }
        Axis {
          Name          ""
          AutoScale     1
          MinValue      0
          MaxValue      1
          Signals       {}
          Untangle      0
          KeepBaseline  off
          BaselineValue 0
        }
      }
    }""")

# ---------- 采集端口簇（Output = XML-RPC 数据出口） ----------
OUTSIG = ["ua", "ub", "uc", "rUa", "rUb", "rUc", "riLa", "riLb", "riLc",
          "iN", "Vmid", "Vbus"]
for i, tag in enumerate(OUTSIG):
    from_blk(f"F_o{i}", tag, (1740, 660 + 20 * i))
comp("SignalMux", "MuxOut", (1870, 730), [("Width", "12")], direction="right",
     show="off")
w("    Component {")
w("      Type          Output")
w('      Name          "CMD_Meas"')
w("      Show          on")
w("      Position      [1950, 730]")
w("      Direction     right")
w("      Flipped       off")
w("      LabelPosition north")
param("Index", "1", show="on")
param("Width", "12")
w("    }")

# ============================================================
# 电气连接
# ============================================================
# 正轨 P（y=105）
conn("Wire", "Rsdc", 2,
     [("CdcP", 1, [(215, Y_P)]), ("RbalP", 1, [(275, Y_P)]),
      ("Vbus_m", 1, [(340, Y_P)]),
      ("FET_AH", 1, [(LEG["A"], Y_P)]), ("FET_BH", 1, [(LEG["B"], Y_P)]),
      ("FET_CH", 1, [(LEG["C"], Y_P)])],
     points=(140, Y_P))
wire("Vdc", 1, "Rsdc", 1)
# 负轨（y=480）
conn("Wire", "Vdc", 2,
     [("CdcN", 2, [(215, Y_NEG)]), ("RbalN", 2, [(275, Y_NEG)]),
      ("Vbus_m", 2, [(340, Y_NEG)]), ("Vmid_m", 2, [(390, Y_NEG)]),
      ("FET_AL", 2, [(LEG["A"], Y_NEG)]), ("FET_BL", 2, [(LEG["B"], Y_NEG)]),
      ("FET_CL", 2, [(LEG["C"], Y_NEG)])],
     points=(140, Y_NEG))
# 中点 M 节点（分裂电容中点 = N 线；含右侧 N 母线 M 段）
conn("Wire", "CdcP", 2,
     [("CdcN", 1, None),
      ("RbalP", 2, [(275, Y_M)]),
      ("RbalN", 1, [(275, Y_M)]),
      ("Vmid_m", 1, [(390, Y_M)]),
      ("ua", 2, [(1105, Y_M)]),
      ("ub", 2, None),
      ("Cf_A", 2, [(X_MDROP, Y_M), (X_MDROP, Y_NBUS), (DCOL["A"], Y_NBUS)]),
      ("Cf_B", 2, [(X_MDROP, Y_M), (X_MDROP, Y_NBUS), (DCOL["B"], Y_NBUS)]),
      ("Cf_C", 2, [(X_MDROP, Y_M), (X_MDROP, Y_NBUS), (DCOL["C"], Y_NBUS)]),
      ("iN", 1, [(X_MDROP, Y_M), (X_MDROP, Y_NBUS)])],
     points=(215, Y_M))
# 桥臂中点 → 相行
for ph in "ABC":
    conn("Wire", f"FET_{ph}H", 2,
         [(f"FET_{ph}L", 1, None), (AMI[ph], 1, None)],
         points=(LEG[ph], ROW[ph]))
    wire(AMI[ph], 2, f"Lf_{ph}", 1)
    wire(f"Lf_{ph}", 2, f"Rdcr_{ph}", 1)
# 输出节点：电压表 / 负载栈 / 阻尼栈 三路分支
conn("Wire", "Rdcr_A", 2,
     [("ua", 1, [(1105, ROW["A"])]),
      ("iLa", 1, [(LCOL["A"], ROW["A"])]),
      ("Rcd_A", 1, [(DCOL["A"], ROW["A"])])],
     points=(1060, ROW["A"]))
conn("Wire", "Rdcr_B", 2,
     [("ub", 1, [(1140, ROW["B"])]),
      ("SW_B", 2, [(LCOL["B"], ROW["B"])]),
      ("Rcd_B", 1, [(DCOL["B"], ROW["B"])])],
     points=(1060, ROW["B"]))
conn("Wire", "Rdcr_C", 2,
     [("uc", 1, [(1160, ROW["C"])]),
      ("SW_C", 2, [(LCOL["C"], ROW["C"])]),
      ("Rcd_C", 1, [(DCOL["C"], ROW["C"])])],
     points=(1060, ROW["C"]))
# 负载垂直栈内部
wire("SW_B", 1, "iLb", 1)
wire("SW_C", 1, "iLc", 1)
wire("iLa", 2, "RL_A", 2)
wire("iLb", 2, "RL_B", 2)
wire("iLc", 2, "RL_C", 2)
# 阻尼栈内部
for ph in "ABC":
    wire(f"Rcd_{ph}", 2, f"Cf_{ph}", 1)
# 负载 N 节点（经 iN 电流表回中点）
conn("Wire", "RL_A", 1,
     [("uc", 2, [(1160, Y_NBUS)]),
      ("RL_B", 1, [(LCOL["B"], Y_NBUS)]),
      ("RL_C", 1, [(LCOL["C"], Y_NBUS)]),
      ("iN", 2, None)],
     points=(LCOL["A"], Y_NBUS))

# ============================================================
# 信号连接
# ============================================================
# 就地 Goto：电压/电流表
sig("ua", 3, "G_ua", 1)
sig("ub", 3, "G_ub", 1)
sig("uc", 3, "G_uc", 1, pts=[(1185, 415)])
for ph in "ABC":
    a = AMI[ph]
    sig(a, 3, f"G_{a}", 1, pts=[(860, ROW[ph] - 30 if ph != "C" else 330)])
sig("iLa", 3, "G_iLa", 1)
sig("iLb", 3, "G_iLb", 1)
sig("iLc", 3, "G_iLc", 1)
sig("iN", 3, "G_iN", 1)
sig("Vbus_m", 3, "G_Vbus", 1)
sig("Vmid_m", 3, "G_Vmid", 1)
# 甩载指令
sig("StepLoad", 1, "G_sld", 1)
sig("F_sldB", 1, "SW_B", 3)
sig("F_sldC", 1, "SW_C", 3)
# 控制 Mux 扇入（错开 5px 的折线列；k 从 0~14）
CTL_Y = [800 + 20 * i for i in range(7)] + [945 + 20 * i for i in range(8)]
CTL_NM = [nm for nm, _ in CTL_SRC[0]] + [nm for nm, _ in CTL_SRC[1]]
for k, (nm, ys) in enumerate(zip(CTL_NM, CTL_Y)):
    yin = 930 + (k - 7) * 10
    xj = 130 + 5 * k
    sig(nm, 1, "MuxCtl", 2 + k, pts=[(xj, ys), (xj, yin)])
sig("MuxCtl", 1, "Src_QPR_Ctrl", 1)
sig("Src_QPR_Ctrl", 2, "DemuxD", 1)
# 占空比 → 比较器（每相一路扇出到高/低两只比较器）
DUTY_FAN = [("A", 2, 920, 505), ("B", 3, 930, 510), ("C", 4, 940, 515)]
for ph, t, yd, xj in DUTY_FAN:
    yh, yl = CMPY[ph]
    conn("Signal", "DemuxD", t,
         [(f"CmpH_{ph}", 1, [(xj, yh - 5)]),
          (f"CmpL_{ph}", 2, [(xj, yl + 5)])],
         points=(xj, yd))
# 三角波分配脊柱（x=620）
conn("Signal", "Tri", 1,
     [("CmpH_A", 2, [(620, CMPY["A"][0] + 5)]),
      ("CmpL_A", 1, [(620, CMPY["A"][1] - 5)]),
      ("CmpH_B", 2, [(620, CMPY["B"][0] + 5)]),
      ("CmpL_B", 1, [(620, CMPY["B"][1] - 5)]),
      ("CmpH_C", 2, [(620, CMPY["C"][0] + 5)]),
      ("CmpL_C", 1, [(620, CMPY["C"][1] - 5)])],
     points=(620, 1145))
# 比较器 → 门极 Goto
for ph in "ABC":
    yh, yl = CMPY[ph]
    sig(f"CmpH_{ph}", 3, f"G_g{ph}H", 1)
    sig(f"CmpL_{ph}", 3, f"G_g{ph}L", 1)
    sig(f"F_g{ph}H", 1, f"FET_{ph}H", 3)
    sig(f"F_g{ph}L", 1, f"FET_{ph}L", 3)
# 监控簇：From → RMS → (Display + RMS 值 Goto)
for nm, tag, disp, rtag, y in MONI:
    sig(f"F_{nm}", 1, f"RMS_{nm[1:]}", 1)
    conn("Signal", f"RMS_{nm[1:]}", 2,
         [(disp, 1, None), (f"G_{rtag}", 1, None)],
         points=(1830, y))
sig("F_dVbus", 1, "Disp_Vbus", 1)
sig("F_dVmid", 1, "Disp_Vmid", 1)
# 示波器簇（折线列错开）
for k, (nm, tag, ys) in enumerate(SCV):
    yin = 515 + (k - 1) * 10
    if ys == yin:
        sig(nm, 1, "MuxScV", 2 + k)
    else:
        sig(nm, 1, "MuxScV", 2 + k, pts=[(1800 + 5 * k, ys), (1800 + 5 * k, yin)])
for k, (nm, tag, ys) in enumerate(SCI):
    yin = 565 + int((k - 1.5) * 10)
    sig(nm, 1, "MuxScI", 2 + k, pts=[(1815 + 5 * k, ys), (1815 + 5 * k, yin)])
sig("MuxScV", 1, "Scope", 1, pts=[(1900, 515), (1900, 535)])
sig("MuxScI", 1, "Scope", 2, pts=[(1905, 565), (1905, 545)])
# 采集 Mux 扇入 → Output 端口
for k, tag in enumerate(OUTSIG):
    ys = 660 + 20 * k
    yin = 730 + (k - 5.5) * 10
    yin = int(yin)
    xj = 1795 + 5 * k
    sig(f"F_o{k}", 1, "MuxOut", 2 + k, pts=[(xj, ys), (xj, yin)])
sig("MuxOut", 1, "CMD_Meas", 1)

w("  }")   # Schematic
w("}")     # Plecs

text = buf.getvalue()
# 括号平衡检查（忽略引号内内容）
depth = 0
inq = False
prev = ""
for ch in text:
    if ch == '"' and prev != "\\":
        inq = not inq
    elif not inq:
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
    prev = ch
assert depth == 0, f"括号不平衡: {depth}"
assert not inq, "引号不闭合"

with open(OUT, "w", encoding="utf-8", newline="\n") as f:
    f.write(text)
print(f"已生成 {OUT}（{len(text)} 字节，括号平衡 OK）")
