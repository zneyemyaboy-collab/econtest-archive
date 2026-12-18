#!/usr/bin/env python3
from __future__ import annotations

import argparse
import itertools
import json
from pathlib import Path
import shutil
import xmlrpc.client


LABELS = ["Iref", "unbalance_pct", "is_a_rms", "is_b_rms", "is_c_rms", "ua_rms", "ub_rms", "uc_rms", "p_total_w"]


def channels(values):
    if values and all(isinstance(item, list) for item in values[: len(LABELS)]):
        return [[float(x) for x in channel] for channel in values[: len(LABELS)]]
    first = values[0]
    return [[float(x) for x in channel] for channel in first[: len(LABELS)]]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("model")
    parser.add_argument("--port", type=int, default=1080)
    parser.add_argument("--work-dir", default="work/plecs_param_sweep")
    parser.add_argument("--case", choices=["300", "321"], default="300")
    parser.add_argument("--rdamp", default="2.0,2.5,3.0,3.5,4.0")
    parser.add_argument("--kpv", default="-0.06,-0.02,0.0,0.04")
    parser.add_argument("--lsrc", default="0.0045")
    args = parser.parse_args()

    src = Path(args.model).resolve()
    work_dir = Path(args.work_dir).resolve()
    work_dir.mkdir(parents=True, exist_ok=True)
    dst = work_dir / "sweep_model.plecs"
    shutil.copy2(src, dst)

    server = xmlrpc.client.ServerProxy(f"http://127.0.0.1:{args.port}/RPC2", allow_none=True)
    model_name = dst.stem
    try:
      server.plecs.close(model_name)
    except Exception:
      pass
    server.plecs.load(str(dst))

    base_case = {"CompEnable": 1, "BCLoadAfter": 0 if args.case == "300" else 1, "LoadStepTime": 0}
    rdamps = [float(x) for x in args.rdamp.split(",") if x.strip()]
    kpvs = [float(x) for x in args.kpv.split(",") if x.strip()]
    lsrc = float(args.lsrc)
    results = []

    try:
      for rdamp, kpv in itertools.product(rdamps, kpvs):
          opts = {"ModelVars": {**base_case, "Lsrc": lsrc, "SrcRdamp": rdamp, "SrcKpV": kpv}}
          result = server.plecs.simulate(model_name, opts)
          ch = channels(result["Values"])
          final = {label: ch[idx][-1] for idx, label in enumerate(LABELS)}
          score = final["unbalance_pct"] + max(0.0, final["p_total_w"] - 75.0) * 10.0
          item = {"rdamp": rdamp, "kpv": kpv, "score": score, **final}
          results.append(item)
          print(json.dumps(item, ensure_ascii=False), flush=True)
    finally:
      try:
          server.plecs.close(model_name)
      except Exception:
          pass

    best = sorted(results, key=lambda item: item["score"])[0] if results else None
    print(json.dumps({"best": best, "count": len(results)}, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
