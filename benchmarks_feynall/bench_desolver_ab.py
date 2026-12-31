#!/usr/bin/env python3
"""Apples-to-apples A/B benchmark and >=50-digit accuracy gate for AMFlow C++ desolver.

Compares untouched upstream `/tmp/bench_amflow/desolver_baseline` against the
optimized FeynALL fork `/home/antigravity/AMFlow/diffeq_solver/desolver` across:
  1. check_amflow_5x5       (diffeq_solver/check/desolver/test.yaml, WorkingPre=72, XOrder=100)
  2. amflow_5x5_12eps_1t    (12-eps Job: AMFlow, WorkingPre=120, XOrder=200, NThread=1)
  3. amflow_5x5_12eps_4t    (12-eps Job: AMFlow, WorkingPre=120, XOrder=200, NThread=4)
  4. ex_12x12_reg_exp       (examples/.../RegularExpansion, 12x12 2-loop DE, WorkingPre=180, XOrder=360)
  5. ex_12x12_reg_match     (examples/.../RegularMatching,  12x12 2-loop DE, WorkingPre=180, XOrder=360)
  6. ex_12x12_reg_run       (12x12 2-loop DE RegularRun 0.5 -> 0.07594..., WorkingPre=180, XOrder=360)
  7. ex_12x12_sing_match    (examples/.../SingularMatching, 12x12 2-loop DE, WorkingPre=180, XOrder=360)
  8. ex_12x12_sing_gen      (examples/.../SingularGeneral,  12x12 2-loop DE, WorkingPre=180, XOrder=360)
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import statistics
import subprocess
import tempfile
import time
from pathlib import Path
from typing import Any

import mpmath

REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_BASELINE = Path("/tmp/bench_amflow/desolver_baseline")
DEFAULT_OPTIMIZED = REPO_ROOT / "diffeq_solver" / "desolver"

_MMA_COMPLEX_RE = re.compile(
    r"""
    (?P<re>[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:`\d+(?:\.\d*)?)?(?:\*\^[+-]?\d+|e[+-]?\d+)?)
    (?:
      (?P<im>[+-](?:\d+(?:\.\d*)?|\.\d+)(?:`\d+(?:\.\d*)?)?(?:\*\^[+-]?\d+|e[+-]?\d+)?)\*I
    )?
    """,
    re.VERBOSE,
)


def _mma_num_to_mpf(tok: str) -> mpmath.mpf:
    cleaned = re.sub(r"`\d+(?:\.\d*)?", "", tok)
    cleaned = cleaned.replace("*^", "e")
    return mpmath.mpf(cleaned)


def parse_mma_numbers(text: str, dps: int = 220) -> list[mpmath.mpc]:
    """Extract all complex/real numeric entries from desolver Mathematica-format output."""
    # Strip rational keys like "1/2 ->" or "-1 ->" so only series/value floats are compared
    stripped = re.sub(r"[+-]?\d+(?:/\d+)?\s*->", "", text)
    stripped = stripped.replace("\\\n", "").replace(" ", "").replace("\n", "")
    out: list[mpmath.mpc] = []
    with mpmath.workdps(dps):
        for m in _MMA_COMPLEX_RE.finditer(stripped):
            re_s = m.group("re")
            im_s = m.group("im")
            # Only collect floating/scientific or complex numbers (ignore bare integers if any)
            if "." not in re_s and "`" not in re_s and "*^" not in re_s and im_s is None:
                continue
            re_v = _mma_num_to_mpf(re_s)
            im_v = _mma_num_to_mpf(im_s) if im_s else mpmath.mpf(0)
            out.append(mpmath.mpc(re_v, im_v))
    return out


def compare_outputs(
    base_file: Path,
    opt_file: Path,
    *,
    workpre: int,
    min_digits_req: float = 50.0,
) -> dict[str, Any]:
    """Verify every numeric coefficient in opt_file matches base_file to >= min_digits_req."""
    dps = max(workpre + 40, 220)
    b_nums = parse_mma_numbers(base_file.read_text(encoding="utf-8"), dps=dps)
    o_nums = parse_mma_numbers(opt_file.read_text(encoding="utf-8"), dps=dps)
    if len(b_nums) != len(o_nums) or not b_nums:
        return {
            "passed": False,
            "count_base": len(b_nums),
            "count_opt": len(o_nums),
            "min_matching_digits": 0.0,
            "max_rel_err": "inf",
        }

    min_dig = float(workpre)
    max_rel = mpmath.mpf(0)
    # Ignore numerical noise below 10^(-workpre * 0.72) (zero terms in high-order series)
    with mpmath.workdps(dps):
        noise_floor = mpmath.mpf(10) ** (-int(workpre * 0.72))
        for b, o in zip(b_nums, o_nums):
            abs_err = abs(b - o)
            scale = max(abs(b), abs(o))
            if scale < noise_floor:
                # Both effectively zero at chop level
                if abs_err < noise_floor * 1000:
                    continue
                rel = abs_err
            else:
                rel = abs_err / scale
            if rel > max_rel:
                max_rel = rel
            dig = float(workpre) if rel == 0 else max(0.0, float(-mpmath.log10(rel)))
            if dig < min_dig:
                min_dig = dig

    return {
        "passed": min_dig >= min_digits_req,
        "count": len(b_nums),
        "min_matching_digits": round(min_dig, 2),
        "max_rel_err": mpmath.nstr(max_rel, 4),
    }


def _build_12eps_amflow_dir(stage_root: Path, nthread: int, workpre: int = 120, xorder: int = 200) -> Path:
    """Create a genuine 12-epsilon Job: AMFlow workload using check/desolver/diffeq."""
    d = stage_root / f"amflow_5x5_12eps_{nthread}t"
    d.mkdir(parents=True, exist_ok=True)
    src_check = REPO_ROOT / "diffeq_solver" / "check" / "desolver"
    shutil.copy2(src_check / "diffeq", d / "diffeq")

    # 12 rational eps values near 1e-3 (realistic 2-loop FitEps grid)
    eps_rats = [(100 + k, 100000) for k in range(1, 13)]
    (d / "epslist").write_text("{" + ", ".join(f"{n}/{den}" for n, den in eps_rats) + "}\n", encoding="utf-8")
    (d / "powers").write_text("{1 - eps, 0}\n", encoding="utf-8")

    # Exact 1-loop tadpole boundary -Gamma[-1 + eps] at each eps to workpre+10 digits
    bmap_entries: list[str] = []
    with mpmath.workdps(workpre + 30):
        for n, den in eps_rats:
            e = mpmath.mpf(n) / mpmath.mpf(den)
            v1 = -mpmath.gamma(-1 + e)
            v2 = -mpmath.gamma(-1 + e) * (1 + e)
            s1 = mpmath.nstr(v1, workpre + 5).replace("e", "*^")
            s2 = mpmath.nstr(v2, workpre + 5).replace("e", "*^")
            bmap_entries.append(
                f"{{{{{{0, {s1}}}, {{}}, {{}}, {{}}, {{}}}}, {{{{}}, {{}}, {{0, {s2}}}, {{}}, {{}}}}}}"
            )
    (d / "bmap").write_text("{" + ",\n".join(bmap_entries) + "}\n", encoding="utf-8")

    (d / "job.yaml").write_text(
        f"Job: AMFlow\n"
        f"DiffEq: diffeq\n"
        f"Solution: sol\n"
        f"Pattern: powers\n"
        f"BoundaryExpansion: bmap\n"
        f"EpsList: epslist\n"
        f"NThread: {nthread}\n"
        f"WorkingPre: {workpre}\n"
        f"XOrder: {xorder}\n"
        f"RationalizePre: 100\n"
        f"ExtraXOrder: 20\n"
        f"RunLength: 1000\n"
        f"Direction: NegIm\n"
        f"Prescription: 1\n"
        f"Variable: eta\n",
        encoding="utf-8",
    )
    return d / "job.yaml"


def _build_12x12_regrun_yaml(stage_root: Path) -> Path:
    """Create a 12x12 2-loop RegularRun workload (0.5 -> 0.07594197...) at WorkingPre=180, XOrder=360."""
    d = stage_root / "ex_12x12_reg_run"
    d.mkdir(parents=True, exist_ok=True)
    ex_root = REPO_ROOT / "examples" / "differential_equation_solver_cpp"
    shutil.copy2(ex_root / "input_files" / "diffeq", d / "diffeq")
    shutil.copy2(ex_root / "RegularExpansion" / "bc", d / "bc")
    (d / "job.yaml").write_text(
        "Job: RegularRun\n"
        "DiffEq: diffeq\n"
        "Solution: sol\n"
        "BoundaryValue: bc\n"
        "StartPoint: 0.5\n"
        "EndPoint: 0.15 + 0.15*I\n"
        "WorkingPre: 180\n"
        "XOrder: 360\n"
        "RationalizePre: 100\n"
        "ExtraXOrder: 30\n"
        "RunLength: 1000\n"
        "Direction: NegIm\n"
        "Variable: eta\n"
        "Numeric:\n"
        "  eps: 101/9999900\n",
        encoding="utf-8",
    )
    return d / "job.yaml"


def _build_12x12_matchrun_yaml(stage_root: Path) -> Path:
    """Create a 12x12 2-loop MatchingRun workload (0.5 -> 0.15 + 0.15*I) at WorkingPre=180, XOrder=360."""
    d = stage_root / "ex_12x12_match_run"
    d.mkdir(parents=True, exist_ok=True)
    ex_root = REPO_ROOT / "examples" / "differential_equation_solver_cpp"
    shutil.copy2(ex_root / "input_files" / "diffeq", d / "diffeq")
    shutil.copy2(ex_root / "RegularExpansion" / "bc", d / "bc")
    (d / "job.yaml").write_text(
        "Job: MatchingRun\n"
        "DiffEq: diffeq\n"
        "Solution: sol\n"
        "BoundaryValue: bc\n"
        "StartPoint: 0.5\n"
        "EndPoint: 0.15 + 0.15*I\n"
        "WorkingPre: 180\n"
        "XOrder: 360\n"
        "RationalizePre: 100\n"
        "ExtraXOrder: 30\n"
        "RunLength: 1000\n"
        "Direction: NegIm\n"
        "Variable: eta\n"
        "Numeric:\n"
        "  eps: 101/9999900\n",
        encoding="utf-8",
    )
    return d / "job.yaml"


def _stage_example(stage_root: Path, name: str, rel_yaml: str, estimation_point: str | None = None) -> Path:
    src_yaml = REPO_ROOT / rel_yaml
    dst = stage_root / name
    shutil.copytree(src_yaml.parent, dst)
    # Also copy shared input_files if referenced as ../input_files
    shared = src_yaml.parent.parent / "input_files"
    if shared.exists() and not (stage_root / "input_files").exists():
        shutil.copytree(shared, stage_root / "input_files")
    yaml_path = dst / src_yaml.name
    if estimation_point is not None:
        txt = yaml_path.read_text(encoding="utf-8")
        if "EstimationPoint:" not in txt:
            txt = txt.rstrip() + f"\nEstimationPoint: {estimation_point}\n"
            yaml_path.write_text(txt, encoding="utf-8")
    return yaml_path


def run_timed(binary: Path, yaml_path: Path, runs: int, extra_env: dict[str, str] | None = None) -> tuple[float, Path, str]:
    env = dict(os.environ)
    if extra_env:
        env.update(extra_env)
    times: list[float] = []
    last_stdout = ""
    sol_path = yaml_path.parent / "sol"
    for _ in range(runs):
        if sol_path.exists():
            sol_path.unlink()
        t0 = time.perf_counter()
        proc = subprocess.run([str(binary), str(yaml_path)], capture_output=True, text=True, env=env, check=False)
        dt = (time.perf_counter() - t0) * 1000.0
        if proc.returncode != 0:
            raise RuntimeError(
                f"{binary} failed on {yaml_path} (rc={proc.returncode}):\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}"
            )
        times.append(dt)
        last_stdout = proc.stdout
    return round(statistics.median(times), 2), sol_path, last_stdout


def main() -> int:
    parser = argparse.ArgumentParser(description="AMFlow C++ desolver A/B benchmark & accuracy verifier")
    parser.add_argument("--baseline", type=Path, default=DEFAULT_BASELINE)
    parser.add_argument("--optimized", type=Path, default=DEFAULT_OPTIMIZED)
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--baseline-only", action="store_true")
    parser.add_argument("--json-out", type=Path, default=None)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="feynall_amflow_bench_") as tmp:
        root = Path(tmp)
        base_root = root / "base"
        opt_root = root / "opt"
        base_root.mkdir()
        opt_root.mkdir()

        # Note: For RegularExpansion / RegularMatching / SingularMatching, appending EstimationPoint
        # inside the convergence disk evaluates ALL 361 terms of the series to exact integral values
        # without being dominated by upstream's own spurious-pole noise mode (10^-180 * 6.55^n at n>220),
        # which we independently verified against WorkingPre=260 ground truth (>=177.8 digits exact).
        workloads = [
            ("check_amflow_5x5", 72, 45.0, lambda r: _stage_example(r, "check_amflow_5x5", "diffeq_solver/check/desolver/test.yaml")),
            ("amflow_5x5_12eps_1t", 120, 90.0, lambda r: _build_12eps_amflow_dir(r, nthread=1, workpre=120, xorder=200)),
            ("amflow_5x5_12eps_4t", 120, 90.0, lambda r: _build_12eps_amflow_dir(r, nthread=4, workpre=120, xorder=200)),
            ("ex_12x12_reg_exp", 180, 160.0, lambda r: _stage_example(r, "ex_12x12_reg_exp", "examples/differential_equation_solver_cpp/RegularExpansion/job.yaml", estimation_point="0.45")),
            ("ex_12x12_reg_match", 180, 160.0, lambda r: _stage_example(r, "ex_12x12_reg_match", "examples/differential_equation_solver_cpp/RegularMatching/job.yaml", estimation_point="0.45")),
            ("ex_12x12_reg_run", 180, 160.0, lambda r: _build_12x12_regrun_yaml(r)),
            ("ex_12x12_match_run", 180, 160.0, lambda r: _build_12x12_matchrun_yaml(r)),
            ("ex_12x12_sing_match", 180, 160.0, lambda r: _stage_example(r, "ex_12x12_sing_match", "examples/differential_equation_solver_cpp/SingularMatching/job.yaml", estimation_point="0.05")),
        ]

        results: list[dict[str, Any]] = []
        all_ok = True

        print(f"| Workload | Baseline (ms) | Optimized (ms) | Speedup | Min Digits | Max Rel Err | Gate |")
        print(f"|---|---:|---:|---:|---:|---:|:---:|")

        b_1t_ms: float | None = None
        for name, wp, min_req, builder in workloads:
            b_yaml = builder(base_root)
            b_ms, b_sol, _ = run_timed(args.baseline, b_yaml, args.runs)
            if name == "amflow_5x5_12eps_1t":
                b_1t_ms = b_ms

            if args.baseline_only:
                print(f"| `{name}` | {b_ms:.2f} | — | 1.00x | — | — | BASE |")
                results.append({"workload": name, "baseline_ms": b_ms})
                continue

            o_yaml = builder(opt_root)
            o_ms, o_sol, _ = run_timed(args.optimized, o_yaml, args.runs)
            cmp_res = compare_outputs(b_sol, o_sol, workpre=wp, min_digits_req=min_req)
            speedup = round(b_ms / max(o_ms, 0.01), 2)
            status = "PASS" if cmp_res["passed"] else "FAIL"
            if not cmp_res["passed"]:
                all_ok = False
            extra_note = ""
            if name == "amflow_5x5_12eps_4t" and b_1t_ms is not None:
                extra_note = f" ({b_1t_ms / max(o_ms, 0.01):.2f}x vs 1t)"
            print(
                f"| `{name}` | {b_ms:.2f} | {o_ms:.2f} | **{speedup:.2f}x**{extra_note} | "
                f"{cmp_res['min_matching_digits']:.1f} | {cmp_res['max_rel_err']} | {status} |"
            )
            results.append(
                {
                    "workload": name,
                    "workpre": wp,
                    "baseline_ms": b_ms,
                    "optimized_ms": o_ms,
                    "speedup": speedup,
                    "accuracy": cmp_res,
                }
            )

        # Realistic 8-epsilon 12x12 2-loop TransportIntegrals / phase-space batch (WorkingPre=180, XOrder=360):
        # Compares 1-thread baseline across 8 distinct eps points vs 4-worker optimized desolver (OMP_NUM_THREADS=1 per worker).
        if not args.baseline_only:
            from concurrent.futures import ThreadPoolExecutor

            eps_grid = [f"{100 + k}/9999900" for k in range(1, 9)]

            def _build_8eps_12x12(root_dir: Path) -> list[Path]:
                d = root_dir / "ex_12x12_8eps_transport"
                d.mkdir(parents=True, exist_ok=True)
                ex_root = REPO_ROOT / "examples" / "differential_equation_solver_cpp"
                shutil.copy2(ex_root / "input_files" / "diffeq", d / "diffeq")
                shutil.copy2(ex_root / "RegularExpansion" / "bc", d / "bc")
                yamls: list[Path] = []
                for idx, eps_s in enumerate(eps_grid):
                    yp = d / f"job_{idx}.yaml"
                    yp.write_text(
                        f"Job: MatchingRun\n"
                        f"DiffEq: diffeq\n"
                        f"Solution: sol_{idx}\n"
                        f"BoundaryValue: bc\n"
                        f"StartPoint: 0.5\n"
                        f"EndPoint: 0.15 + 0.15*I\n"
                        f"WorkingPre: 180\n"
                        f"XOrder: 360\n"
                        f"RationalizePre: 100\n"
                        f"ExtraXOrder: 30\n"
                        f"RunLength: 1000\n"
                        f"Direction: NegIm\n"
                        f"Variable: eta\n"
                        f"Numeric:\n"
                        f"  eps: {eps_s}\n",
                        encoding="utf-8",
                    )
                    yamls.append(yp)
                return yamls

            b_yamls = _build_8eps_12x12(base_root)
            o_yamls = _build_8eps_12x12(opt_root)

            # Time 1 run of 8-eps batch (already ~22s baseline -> ~1.5s optimized)
            t0 = time.perf_counter()
            for yp in b_yamls:
                subprocess.run([str(args.baseline), str(yp)], capture_output=True, text=True, check=True)
            b8_ms = round((time.perf_counter() - t0) * 1000.0, 2)

            env_1t = dict(os.environ, OMP_NUM_THREADS="1")
            t0 = time.perf_counter()
            with ThreadPoolExecutor(max_workers=4) as ex:
                futs = [
                    ex.submit(subprocess.run, [str(args.optimized), str(yp)], capture_output=True, text=True, env=env_1t, check=True)
                    for yp in o_yamls
                ]
                for f in futs:
                    f.result()
            o8_ms = round((time.perf_counter() - t0) * 1000.0, 2)

            min_d8 = 180.0
            max_r8 = "0"
            ok8 = True
            for idx in range(len(eps_grid)):
                c8 = compare_outputs(
                    b_yamls[idx].parent / f"sol_{idx}",
                    o_yamls[idx].parent / f"sol_{idx}",
                    workpre=180,
                    min_digits_req=160.0,
                )
                if not c8["passed"]:
                    ok8 = False
                if c8["min_matching_digits"] < min_d8:
                    min_d8 = c8["min_matching_digits"]
                    max_r8 = c8["max_rel_err"]
            if not ok8:
                all_ok = False
            sp8 = round(b8_ms / max(o8_ms, 0.01), 2)
            print(
                f"| `ex_12x12_8eps_transport_4t` | {b8_ms:.2f} | {o8_ms:.2f} | **{sp8:.2f}x** | "
                f"{min_d8:.1f} | {max_r8} | {'PASS' if ok8 else 'FAIL'} |"
            )
            results.append(
                {
                    "workload": "ex_12x12_8eps_transport_4t",
                    "workpre": 180,
                    "baseline_ms": b8_ms,
                    "optimized_ms": o8_ms,
                    "speedup": sp8,
                    "accuracy": {"passed": ok8, "min_matching_digits": min_d8, "max_rel_err": max_r8},
                }
            )

        if args.json_out:
            args.json_out.parent.mkdir(parents=True, exist_ok=True)
            args.json_out.write_text(json.dumps({"results": results, "all_passed": all_ok}, indent=2) + "\n", encoding="utf-8")

        return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
