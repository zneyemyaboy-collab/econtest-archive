#!/usr/bin/env python3
from __future__ import annotations

import argparse
from pathlib import Path
import shutil
import sys
import xmlrpc.client


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("models", nargs="+")
    parser.add_argument("--port", type=int, default=1080)
    parser.add_argument("--work-dir", default="work/plecs_load_check")
    args = parser.parse_args()

    server = xmlrpc.client.ServerProxy(f"http://127.0.0.1:{args.port}/RPC2", allow_none=True)
    work_dir = Path(args.work_dir).resolve()
    work_dir.mkdir(parents=True, exist_ok=True)
    failed = False

    for idx, raw in enumerate(args.models, start=1):
        src = Path(raw).resolve()
        dst = work_dir / f"load_check_{idx}.plecs"
        shutil.copy2(src, dst)
        model_name = dst.stem
        try:
            try:
                server.plecs.close(model_name)
            except Exception:
                pass
            server.plecs.load(str(dst))
            print(f"OK {src}")
        except Exception as exc:
            failed = True
            print(f"FAIL {src}: {type(exc).__name__}: {exc}")
        finally:
            try:
                server.plecs.close(model_name)
            except Exception:
                pass
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
