# -*- coding: utf-8 -*-
"""Final acceptance check on the delivered root-level model file.

PLECS RPC addresses models by FILE BASE NAME and cannot handle non-ASCII, so
the Chinese-named deliverable is copied byte-for-byte to an ASCII shadow file
first; what runs is exactly the delivered content.
"""
import math
import os
import shutil
import xmlrpc.client

import run_sim

HERE = os.path.dirname(os.path.abspath(__file__))
DELIVERED = os.path.join(HERE, "..", "..", "单相整流器_电流闭环PF可调.plecs")
SHADOW = os.path.join(HERE, "accept_shadow.plecs")

shutil.copyfile(DELIVERED, SHADOW)

p = xmlrpc.client.ServerProxy('http://127.0.0.1:1080/RPC2').plecs
p.load(SHADOW.replace("\\", "/"))

ok = True
for phi, pf_exp in [(30.0, math.cos(math.radians(30))), (0.0, 1.0)]:
    r = p.simulate('accept_shadow', {'ModelVars': {'phi_pf_deg': phi}})
    t, sig = run_sim.to_arrays(r)
    m = run_sim.metrics(t, sig)
    line = ('phi=%+5.1f  Vdc=%7.2f  Is=%6.2f  P=%7.1f  PF=%+6.4f (exp %5.4f)  '
            'disp=%+6.2f deg  THD=%4.2f%%' % (phi, m['Vdc_mean'], m['Is_rms'],
                                              m['P_W'], m['PF'], pf_exp,
                                              m['disp_deg'], m['THD_pct']))
    good = abs(m['Vdc_mean'] - 400) < 2 and abs(m['PF'] - pf_exp) < 0.02
    ok = ok and good
    print(line, 'PASS' if good else 'FAIL')

try:
    p.close('accept_shadow')
except xmlrpc.client.Fault:
    pass
print('FINAL:', 'PASS' if ok else 'FAIL')
