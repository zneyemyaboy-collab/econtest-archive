# -*- coding: utf-8 -*-
"""Generator: single-phase PWM boost rectifier, current closed loop, adjustable PF.

Layout v2 — restyled to match the user's GUI-authored workspace models:
5 px grid; power stage top (rails y=55/325, legs x=240/375); measurements
tagged via Goto/From (us, iS, Vdc, iref, m, PWM1/PWM2) instead of long wires;
control chains bottom, left-to-right on shared y baselines (dx 45-75);
monitoring cluster (RMS+Display) top-right; capture Mux/Output + scopes right.
Terminal pixel offsets solved from the user's own files; wire bends land on
the exact-confidence terminal axis so every segment is orthogonal.

Control structure (unchanged from v1, electrically verified):
  outer:  e_v = Vdc_ref - Vdc -> PI (clamped) -> I_m
  ref:    i_ref = I_m * sin(w0*t - phi_pf_deg*pi/180)  (PF = cos(phi), phi>0 lagging)
  inner:  e_i = i_ref - i_s -> Kp_i + Kr_i*s/(s^2+w0^2) -> u
  mod:    m = sat((v_s - u)/Vdc_ref, +/-1) -> bipolar PWM @ fsw
  PWM1 -> FETD & FETD3 (diagonal), PWM2 = NOT -> FETD1 & FETD2

Usage: python gen_model.py [output.plecs]
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_OUT = os.path.join(HERE, "PWM_Rect_CC.plecs")

INIT_CMDS = ("Vs_rms=220; f0=50; w0=2*pi*f0; L_boost=10e-3; C_dc=5e-3; R_load=60; "
             "Vdc_ref=400; phi_pf_deg=0; fsw=10000; "
             "Kp_v=0.4; Ki_v=4; Im_max=50; Kp_i=60; Kr_i=4000;")

HEADER = '''Plecs {{
  Name          "PWM_Rect_CC"
  Version       "4.8"
  CircuitModel  "ContStateSpace"
  StartTime     "0.0"
  TimeSpan      "1.0"
  Timeout       ""
  Solver        "auto"
  MaxStep       "2e-5"
  InitStep      "-1"
  FixedStep     "1e-3"
  Refine        "1"
  ZCStepSize    "1e-9"
  RelTol        "1e-3"
  AbsTol        "-1"
  TurnOnThreshold "0"
  NonIdealSwitchResistance "1"
  SyncFixedStepTasks "2"
  UseSingleCommonBaseRate "2"
  LossVariableLimitExceededMsg "3"
  NegativeSwitchLossMsg "3"
  DivisionByZeroMsg "3"
  DatatypeOverflowMsg "3"
  DatatypeInheritanceConflictMsg "2"
  ContSampleTimeConflictMsg "2"
  StiffnessDetectionMsg "2"
  MaxConsecutiveZCs "1000"
  AlgebraicLoopWithStateMachineMsg "3"
  AssertionAction "1"
  FixedPointDatatypeOverride "1"
  InitializationCommands "{init}"
  InitialState  "1"
  SystemState   ""
  TaskingMode   "1"
  TaskConfigurations ""
  CodeGenParameterInlining "2"
  CodeGenFloatingPointFormat "2"
  CodeGenAbsTimeUsageMsg "3"
  CodeGenBaseName ""
  CodeGenOutputDir ""
  CodeGenExtraOpts ""
  CodeGenTarget "Generic"
  CodeGenTargetSettings ""
  ExtendedMatrixPrecision "1"
  MatrixSignificanceCheck "2"
  RemoveUnusedStateSpaceOutputs "2"
  EnableStateSpaceSplitting "2"
  DisplayStateSpaceSplitting "1"
  DiscretizationMethod "2"
  ExternalModeSettings ""
  AlgebraicLoopMethod "1"
  AlgebraicLoopTolerance "1e-6"
  ScriptsDialogGeometry ""
  ScriptsDialogSplitterPos "0"
  Terminal {{
    Type          Output
    Index         "1"
  }}
  Schematic {{
    Location      [200, 60; 1330, 800]
    ZoomFactor    1
    SliderPosition [0, 0]
    ShowBrowser   off
    BrowserWidth  100
'''

FOOTER = '''  }
}
'''


def param(var, val, show="off"):
    return ('      Parameter {\n'
            '        Variable      "%s"\n'
            '        Value         "%s"\n'
            '        Show          %s\n'
            '      }\n' % (var, val, show))


def comp(ctype, name, pos, direction="right", flipped="off", label="south",
         params=(), frame=None, show="on", extra=""):
    s = ('    Component {\n'
         '      Type          %s\n'
         '      Name          "%s"\n'
         '      Show          %s\n'
         '      Position      [%d, %d]\n'
         '      Direction     %s\n'
         '      Flipped       %s\n'
         '      LabelPosition %s\n' % (ctype, name, show, pos[0], pos[1],
                                       direction, flipped, label))
    if frame:
        s += '      Frame         [%d, %d; %d, %d]\n' % frame
    for p in params:
        var, val = p[0], p[1]
        pshow = p[2] if len(p) > 2 else "off"
        s += param(var, val, pshow)
    s += extra
    s += '    }\n'
    return s


def reference(src, name, pos, params=()):
    s = ('    Component {\n'
         '      Type          Reference\n'
         '      SrcComponent  "%s"\n'
         '      Name          "%s"\n'
         '      Show          on\n'
         '      Position      [%d, %d]\n'
         '      Direction     up\n'
         '      Flipped       off\n'
         '      LabelPosition south\n'
         '      Frame         [-15, -15; 15, 15]\n' % (src, name, pos[0], pos[1]))
    for var, val in params:
        s += param(var, val)
    s += ('      Terminal {\n'
          '        Type          Input\n'
          '        Position      [-15, 0]\n'
          '        Direction     left\n'
          '      }\n'
          '      Terminal {\n'
          '        Type          Output\n'
          '        Position      [19, 0]\n'
          '        Direction     right\n'
          '      }\n'
          '    }\n')
    return s


def display(name, pos):
    return comp("Display", name, pos, direction="up", label="south",
                frame=(-31, -11, 31, 11),
                params=[("Notation", "1"), ("Precision", "4")])


def mosfet(name, pos, label="east"):
    return comp("MosfetWithDiode", name, pos, direction="up", label=label,
                params=[("Ron", "1e-3"), ("s_init", "0"), ("thermal", ""),
                        ("Rth", "0"), ("T_init", "")])


def goto(name, tag, pos, direction="right"):
    return comp("Goto", name, pos, direction=direction, show="off",
                params=[("Tag", tag), ("Visibility", "1")])


def from_(name, tag, pos, direction="right"):
    return comp("From", name, pos, direction=direction, show="off",
                params=[("Tag", tag), ("Visibility", "1")])


def gain(name, k, pos, kshow="off"):
    return comp("Gain", name, pos,
                params=[("K", k, kshow), ("Multiplication", "1"),
                        ("DataType", "11"), ("DataTypeOverflowMode", "1")])


def sum_(name, signs, pos):
    return comp("Sum", name, pos, direction="up", show="off",
                params=[("IconShape", "1"), ("Inputs", signs),
                        ("DataType", "11"), ("DataTypeOverflowMode", "1")])


def pts(plist):
    return "; ".join("%d, %d" % (x, y) for (x, y) in plist)


def wire(src, sterm, dst=None, dterm=None, points=None, branches=None, sig=False):
    """branches: list of (points_or_None, dstname, dstterm)."""
    s = ('    Connection {\n'
         '      Type          %s\n'
         '      SrcComponent  "%s"\n'
         '      SrcTerminal   %d\n' % ("Signal" if sig else "Wire", src, sterm))
    if branches:
        assert points, "multi-branch connection needs an anchor Points"
        s += '      Points        [%s]\n' % pts(points)
        for bp, bd, bt in branches:
            s += '      Branch {\n'
            if bp:
                s += '        Points        [%s]\n' % pts(bp)
            s += ('        DstComponent  "%s"\n'
                  '        DstTerminal   %d\n'
                  '      }\n' % (bd, bt))
    else:
        if points:
            s += '      Points        [%s]\n' % pts(points)
        s += ('      DstComponent  "%s"\n'
              '      DstTerminal   %d\n' % (dst, dterm))
    s += '    }\n'
    return s


SCOPE_TEMPLATE = '''    Component {
      Type          Scope
      Name          "%s"
      Show          on
      Position      [%d, %d]
      Direction     up
      Flipped       off
      LabelPosition south
      Location      [512, 264; 862, 685]
      State         "AAAA/wAAAAD9AAAAAgAAAAEAAAAAAAAAAPwCAAAAA/sAAAAQAFoAbwBvA"
"G0AQQByAGUAYQAAAAAA/////wAAAD8A////+wAAABQAUwBhAHYAZQBkAFYAaQBlAHcAcwAAAAAA//"
"///wAAAH4A////+wAAAAwAVAByAGEAYwBlAHMAAAAAAP////8AAAB+AP///wAAAAMAAAAAAAAAAPw"
"BAAAAAfsAAAAUAEQAYQB0AGEAVwBpAGQAZwBlAHQAAAAAAP////8AAABfAP///wAAAbYAAAHvAAAA"
"BAAAAAQAAAAIAAAACPwAAAABAAAAAgAAAAEAAAAOAFQAbwBvAGwAQgBhAHIBAAAAAP////8AAAAAA"
"AAAAA=="
      SavedViews    "AAAAAgAAAAA="
      HeaderState   "AAAA/wAAAAAAAAABAAAAAQAAAAAAAAAAAAAAAAAAAAAL/gMAAAAJAAAAA"
"QAAAH0AAAADAAAAfQAAAAIAAAB9AAAABQAAAH0AAAAEAAAAfQAAAAcAAAB9AAAABgAAAH0AAAAJAA"
"AAfQAAAAgAAAB9AAAA9AAAAAsBAAABAAAAAAAAAAAAAAAAff////8AAACBAAAAAAAAAAsAAADXAAA"
"AAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAA"
"AAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAAAAAAAAAAQAAAAAAA"
"AAdAAAAAQAAAAAAAAPoAAAAAB0="
      PlotPalettes  "AAAAAQAAAAEAAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
      Axes          "1"
      TimeRange     "0.0"
      ScrollingMode "1"
      SingleTimeAxis "1"
      Open          "0"
      Ts            "-1"
      SampleLimit   "0"
      XAxisLabel    "Time / s"
      ShowLegend    "1"
      Axis {
        Name          ""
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
        AxisLabel         "Frequency / Hz"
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
      }
    }
'''


def build():
    c = []

    # ================= power stage (top, rails y=55/325, legs x=240/375) ==========
    c.append(mosfet("FETD", (240, 115)))          # top-left,  PWM1
    c.append(mosfet("FETD1", (375, 115)))         # top-right, PWM2
    c.append(mosfet("FETD2", (240, 260)))         # bot-left,  PWM2
    c.append(mosfet("FETD3", (375, 260)))         # bot-right, PWM1
    c.append(comp("ACVoltageSource", "V_ac", (120, 180), direction="down",
                  flipped="on", label="east",
                  params=[("V", "Vs_rms*sqrt(2)"), ("w", "w0"), ("phi", "0")]))
    c.append(comp("Ammeter", "Am1", (145, 145), direction="left", label="south"))
    c.append(comp("Inductor", "L1", (195, 145), direction="left", label="north",
                  params=[("L", "L_boost", "on"), ("i_init", "0")]))
    c.append(comp("Capacitor", "C1", (455, 190), direction="down", flipped="on",
                  label="west",
                  params=[("C", "C_dc", "on"), ("v_init", "Vs_rms*sqrt(2)")]))
    c.append(comp("Resistor", "R1", (520, 190), direction="up", label="east",
                  params=[("R", "R_load", "on")]))
    c.append(comp("Voltmeter", "Vm1", (580, 190), direction="up", label="west"))
    c.append(comp("Voltmeter", "Vm2", (70, 180), direction="up", label="west"))

    # gate From blocks: 45 px left of each switch, output touches the gate pin
    c.append(from_("From_g1", "PWM1", (195, 115)))
    c.append(from_("From_g2", "PWM2", (330, 115)))
    c.append(from_("From_g3", "PWM2", (195, 260)))
    c.append(from_("From_g4", "PWM1", (330, 260)))

    # measurement tags
    c.append(goto("Goto_us", "us", (95, 240), direction="down"))
    c.append(goto("Goto_is", "iS", (185, 80)))
    c.append(goto("Goto_vdc", "Vdc", (635, 190)))

    # ================= monitoring cluster (top-right): scope + RMS/Display ========
    c.append(from_("From_m1", "Vdc", (690, 115)))
    c.append(display("Display_Vdc", (770, 115)))
    c.append(SCOPE_TEMPLATE % ("Scope_Vdc", 760, 75))
    c.append(from_("From_m2", "us", (690, 155)))
    c.append(reference("Components/Control/Filters/RMS Value", "RMS_us",
                       (770, 155), params=[("x0", "0"), ("ts", "0"), ("fs", "f0")]))
    c.append(display("Display_us", (870, 155)))
    c.append(from_("From_m3", "iS", (690, 195)))
    c.append(reference("Components/Control/Filters/RMS Value", "RMS_is",
                       (770, 195), params=[("x0", "0"), ("ts", "0"), ("fs", "f0")]))
    c.append(display("Display_is", (870, 195)))
    c.append(from_("From_s0", "us", (80, 275)))
    c.append(SCOPE_TEMPLATE % ("Scope_us", 135, 275))

    # ================= control row 1 (y=490): voltage loop -> i_ref ===============
    c.append(comp("Constant", "Vref", (100, 465), frame=(-20, -10, 20, 10),
                  params=[("Value", "Vdc_ref", "on"), ("DataType", "10")]))
    c.append(from_("From_c1", "Vdc", (100, 510)))
    c.append(sum_("Sum_ev", "+-", (160, 490)))
    c.append(gain("Kp_v", "Kp_v", (240, 465)))
    c.append(gain("Ki_v", "Ki_v", (240, 515)))
    c.append(comp("Integrator", "Int_v", (320, 515),
                  params=[("ExternalReset", "1"), ("InitialConditionSource", "1"),
                          ("x0", "0"), ("ShowStatePort", "1"), ("EnableWrapping", "1"),
                          ("UpperLimit", "Im_max"), ("LowerLimit", "-Im_max")]))
    c.append(sum_("Sum_piv", "++", (385, 490)))
    c.append(comp("Saturation", "Sat_Im", (460, 490),
                  params=[("UpperLimit", "Im_max"), ("LowerLimit", "-Im_max")]))
    c.append(comp("SineGenerator", "Sine_ref", (460, 530),
                  params=[("Amplitude", "1"), ("Bias", "0"), ("Frequency", "w0"),
                          ("Phase", "-phi_pf_deg*pi/180"), ("Units", "1")]))
    c.append(comp("Product", "Prod_iref", (545, 495), direction="up", show="off",
                  params=[("IconShape", "1"), ("Inputs", "**"), ("DataType", "11"),
                          ("DataTypeOverflowMode", "1")]))
    c.append(goto("Goto_iref", "iref", (615, 495)))

    # ================= control row 2 (y=595): current loop -> PWM =================
    c.append(from_("From_i1", "iref", (100, 590)))
    c.append(from_("From_i2", "iS", (100, 625)))
    c.append(sum_("Sum_ei", "+-", (160, 595)))
    c.append(gain("Kp_i", "Kp_i", (245, 570)))
    c.append(comp("TransferFunction", "PR_res", (245, 625), frame=(-30, -15, 30, 15),
                  params=[("Numerator", "[Kr_i 0]"), ("Denominator", "[1 0 w0^2]"),
                          ("X0", "0")]))
    c.append(sum_("Sum_pr", "++", (330, 595)))
    c.append(from_("From_ff", "us", (335, 560)))
    c.append(sum_("Sum_ff", "+-", (405, 590)))
    c.append(gain("inv_Vdc", "1/Vdc_ref", (480, 590)))
    c.append(comp("Saturation", "Sat_m", (555, 590),
                  params=[("UpperLimit", "1"), ("LowerLimit", "-1")]))
    c.append(goto("Goto_m", "m", (630, 545)))
    c.append(comp("RelationalOperator", "RelOp", (635, 595),
                  params=[("Operator", "5")]))
    c.append(comp("TriangleGenerator", "Tri", (555, 650),
                  params=[("Min", "-1"), ("Max", "1"), ("f", "fsw"),
                          ("DutyCycle", "0.5"), ("Delay", "0")]))
    c.append(goto("Goto_p1", "PWM1", (700, 595)))
    c.append(comp("LogicalOperator", "NotOp", (700, 650), direction="up",
                  params=[("Operator", "6"), ("Inputs", "2")]))
    c.append(goto("Goto_p2", "PWM2", (770, 650)))

    # ================= capture area (right): scope mux + output mux ===============
    c.append(from_("From_s1", "iS", (860, 490)))
    c.append(from_("From_s2", "iref", (860, 530)))
    c.append(comp("SignalMux", "Mux_sc", (935, 510), show="off",
                  params=[("Width", "2")]))
    c.append(SCOPE_TEMPLATE % ("Scope_ac", 1000, 510))

    c.append(from_("From_o1", "us", (860, 550)))
    c.append(from_("From_o2", "iS", (860, 575)))
    c.append(from_("From_o3", "Vdc", (860, 600)))
    c.append(from_("From_o4", "iref", (860, 625)))
    c.append(from_("From_o5", "m", (860, 650)))
    c.append(comp("SignalMux", "Mux_out", (935, 600), show="off",
                  params=[("Width", "5")]))
    c.append(comp("Output", "Out_all", (1000, 600),
                  params=[("Index", "1", "on"), ("Width", "5")]))

    # ================= connections =================
    w = []
    # --- power wires ---
    w.append(wire("FETD", 2, points=[(240, 145)],
                  branches=[(None, "FETD2", 1), (None, "L1", 2)]))
    w.append(wire("FETD1", 2, points=[(375, 210)],
                  branches=[(None, "FETD3", 1),
                            ([(120, 210)], "V_ac", 2),
                            ([(70, 210)], "Vm2", 2)]))
    w.append(wire("FETD", 1, points=[(240, 55)],
                  branches=[([(375, 55)], "FETD1", 1),
                            ([(455, 55)], "C1", 1),
                            ([(520, 55)], "R1", 1),
                            ([(580, 55)], "Vm1", 1)]))
    w.append(wire("FETD2", 2, points=[(240, 325)],
                  branches=[([(375, 325)], "FETD3", 2),
                            ([(455, 325)], "C1", 2),
                            ([(520, 325)], "R1", 2),
                            ([(580, 325)], "Vm1", 2)]))
    w.append(wire("V_ac", 1, points=[(120, 145)],
                  branches=[(None, "Am1", 1),
                            ([(70, 145)], "Vm2", 1)]))
    w.append(wire("Am1", 2, dst="L1", dterm=1))

    # --- gate signals ---
    w.append(wire("From_g1", 1, dst="FETD", dterm=3, sig=True))
    w.append(wire("From_g2", 1, dst="FETD1", dterm=3, sig=True))
    w.append(wire("From_g3", 1, dst="FETD2", dterm=3, sig=True))
    w.append(wire("From_g4", 1, dst="FETD3", dterm=3, sig=True))

    # --- measurement -> Goto tags ---
    w.append(wire("Vm2", 3, points=[(95, 180)], sig=True, dst="Goto_us", dterm=1))
    w.append(wire("Am1", 3, points=[(145, 80)], sig=True, dst="Goto_is", dterm=1))
    w.append(wire("Vm1", 3, dst="Goto_vdc", dterm=1, sig=True))

    # --- monitoring cluster ---
    w.append(wire("From_m1", 1, points=[(710, 115)], sig=True,
                  branches=[(None, "Display_Vdc", 1),
                            ([(710, 75)], "Scope_Vdc", 1)]))
    w.append(wire("From_m2", 1, dst="RMS_us", dterm=1, sig=True))
    w.append(wire("RMS_us", 2, dst="Display_us", dterm=1, sig=True))
    w.append(wire("From_m3", 1, dst="RMS_is", dterm=1, sig=True))
    w.append(wire("RMS_is", 2, dst="Display_is", dterm=1, sig=True))
    w.append(wire("From_s0", 1, dst="Scope_us", dterm=1, sig=True))

    # --- control row 1 ---
    w.append(wire("Vref", 1, points=[(130, 465)], sig=True, dst="Sum_ev", dterm=2))
    w.append(wire("From_c1", 1, points=[(130, 510)], sig=True, dst="Sum_ev", dterm=3))
    w.append(wire("Sum_ev", 1, points=[(190, 490)], sig=True,
                  branches=[([(190, 465)], "Kp_v", 1),
                            ([(190, 515)], "Ki_v", 1)]))
    w.append(wire("Kp_v", 2, points=[(355, 465)], sig=True, dst="Sum_piv", dterm=2))
    w.append(wire("Ki_v", 2, dst="Int_v", dterm=1, sig=True))
    w.append(wire("Int_v", 2, points=[(355, 515)], sig=True, dst="Sum_piv", dterm=3))
    w.append(wire("Sum_piv", 1, dst="Sat_Im", dterm=1, sig=True))
    w.append(wire("Sat_Im", 2, dst="Prod_iref", dterm=2, sig=True))
    w.append(wire("Sine_ref", 1, points=[(515, 530)], sig=True,
                  dst="Prod_iref", dterm=3))
    w.append(wire("Prod_iref", 1, dst="Goto_iref", dterm=1, sig=True))

    # --- control row 2 ---
    w.append(wire("From_i1", 1, dst="Sum_ei", dterm=2, sig=True))
    w.append(wire("From_i2", 1, points=[(120, 625), (120, 600)], sig=True,
                  dst="Sum_ei", dterm=3))
    w.append(wire("Sum_ei", 1, points=[(190, 595)], sig=True,
                  branches=[([(190, 570)], "Kp_i", 1),
                            ([(190, 625)], "PR_res", 1)]))
    w.append(wire("Kp_i", 2, points=[(300, 570)], sig=True, dst="Sum_pr", dterm=2))
    w.append(wire("PR_res", 2, points=[(300, 625)], sig=True, dst="Sum_pr", dterm=3))
    w.append(wire("Sum_pr", 1, dst="Sum_ff", dterm=3, sig=True))
    w.append(wire("From_ff", 1, points=[(375, 560)], sig=True, dst="Sum_ff", dterm=2))
    w.append(wire("Sum_ff", 1, dst="inv_Vdc", dterm=1, sig=True))
    w.append(wire("inv_Vdc", 2, dst="Sat_m", dterm=1, sig=True))
    w.append(wire("Sat_m", 2, points=[(585, 590)], sig=True,
                  branches=[(None, "RelOp", 1),
                            ([(585, 545)], "Goto_m", 1)]))
    w.append(wire("Tri", 1, points=[(605, 650)], sig=True, dst="RelOp", dterm=2))
    w.append(wire("RelOp", 3, points=[(665, 595)], sig=True,
                  branches=[(None, "Goto_p1", 1),
                            ([(665, 650)], "NotOp", 2)]))
    w.append(wire("NotOp", 1, dst="Goto_p2", dterm=1, sig=True))

    # --- capture area ---
    w.append(wire("From_s1", 1, points=[(905, 490), (905, 505)], sig=True,
                  dst="Mux_sc", dterm=2))
    w.append(wire("From_s2", 1, points=[(905, 530), (905, 515)], sig=True,
                  dst="Mux_sc", dterm=3))
    w.append(wire("Mux_sc", 1, dst="Scope_ac", dterm=1, sig=True))
    w.append(wire("From_o1", 1, points=[(900, 550), (900, 580)], sig=True,
                  dst="Mux_out", dterm=2))
    w.append(wire("From_o2", 1, points=[(895, 575), (895, 590)], sig=True,
                  dst="Mux_out", dterm=3))
    w.append(wire("From_o3", 1, dst="Mux_out", dterm=4, sig=True))
    w.append(wire("From_o4", 1, points=[(895, 625), (895, 610)], sig=True,
                  dst="Mux_out", dterm=5))
    w.append(wire("From_o5", 1, points=[(900, 650), (900, 620)], sig=True,
                  dst="Mux_out", dterm=6))
    w.append(wire("Mux_out", 1, dst="Out_all", dterm=1, sig=True))

    return "".join(c) + "".join(w)


def brace_check(text):
    depth = 0
    in_str = False
    for ch in text:
        if ch == '"':
            in_str = not in_str
        elif not in_str:
            if ch == '{':
                depth += 1
            elif ch == '}':
                depth -= 1
                assert depth >= 0, "unbalanced closing brace"
    assert depth == 0, "unbalanced braces: depth %d" % depth
    assert not in_str, "unterminated string"


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUT
    text = HEADER.format(init=INIT_CMDS) + build() + FOOTER
    brace_check(text)
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text)
    print("wrote %s (%d bytes)" % (out, len(text)))


if __name__ == "__main__":
    main()
