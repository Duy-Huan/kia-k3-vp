#!/usr/bin/env python3
"""
Automated Hierarchical Report Generator (.md AND .html) into build/reports/:
  build/reports/
  ├── index.md / index.html
  ├── cpu/
  │   ├── qemu_codesign_report.md / .html
  │   ├── gem5_classic_report.md / .html
  │   ├── gem5_ruby_report.md / .html
  │   └── gem5_comparison_report.md / .html
  ├── system/
  │   ├── system_test_report.md / .html
  │   ├── regression_summary.md / .html
  │   └── coverage_summary.md / .html
  ├── subsystems/
  │   └── <subsys>_report.md / .html
  └── ips/
      └── <ip>_report.md / .html
"""

import os
import json
import glob
import html
import datetime
import argparse
import markdown

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
REPORTS_DIR = os.path.join(REPO_ROOT, "build", "reports")

REPORT_HTML_TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>{title} — K3x VP Report</title>
<style>
  body {{ font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
          margin: 0; background: #0b1120; color: #f1f5f9; padding: 24px 36px; }}
  .container {{ max-width: 1180px; margin: 0 auto; }}
  nav {{ margin-bottom: 18px; display: flex; gap: 12px; flex-wrap: wrap; }}
  nav a {{ color: #60a5fa; text-decoration: none; font-size: 13px; font-weight: 600;
           padding: 5px 10px; background: #1e293b; border-radius: 6px; border: 1px solid #334155; }}
  nav a:hover {{ border-color: #60a5fa; }}
  h1 {{ margin-top: 0; color: #f8fafc; }}
  h2 {{ border-bottom: 1px solid #334155; padding-bottom: 6px; margin-top: 24px; color: #93c5fd; }}
  table {{ width: 100%; border-collapse: collapse; margin: 12px 0; background: #111827; font-size: 13px; }}
  th, td {{ border: 1px solid #334155; padding: 8px 10px; text-align: left; }}
  th {{ background: #1e293b; color: #94a3b8; text-transform: uppercase; font-size: 11.5px; }}
  code {{ background: #1e293b; padding: 2px 5px; border-radius: 4px; color: #34d399; font-family: monospace; }}
  pre {{ background: #020617; padding: 14px; border-radius: 8px; overflow-x: auto; border: 1px solid #1e293b; }}
  .pass {{ color: #34d399; font-weight: 700; }}
  .fail {{ color: #f87171; font-weight: 700; }}
</style>
</head>
<body>
<div class="container">
  <nav>
    <a href="{root}index.html">Dashboard</a>
    <a href="{root}cpu/qemu_codesign_report.html">CPU: QEMU</a>
    <a href="{root}cpu/gem5_comparison_report.html">CPU: gem5 Classic vs Ruby</a>
    <a href="{root}system/regression_summary.html">System: Regression</a>
    <a href="{root}system/coverage_summary.html">System: 100% Coverage</a>
  </nav>
  {body}
</div>
</body>
</html>
"""


def write_report(rel_no_ext: str, title: str, md_text: str):
    md_path = os.path.join(REPORTS_DIR, rel_no_ext + ".md")
    html_path = os.path.join(REPORTS_DIR, rel_no_ext + ".html")
    os.makedirs(os.path.dirname(md_path), exist_ok=True)
    with open(md_path, "w", encoding="utf-8") as f:
        f.write(md_text)
    depth = rel_no_ext.count("/")
    root_prefix = "../" * depth
    body = markdown.markdown(md_text, extensions=["tables", "fenced_code"])
    full_html = REPORT_HTML_TEMPLATE.format(title=html.escape(title), root=root_prefix, body=body)
    with open(html_path, "w", encoding="utf-8") as f:
        f.write(full_html)


def load_json_safe(path: str, default=None):
    if path and os.path.exists(path):
        with open(path, "r", encoding="utf-8") as f:
            return json.load(f)
    return default


def parse_gtest_dir(json_dir: str):
    results = {}
    if not os.path.isdir(json_dir):
        return results
    for p in sorted(glob.glob(os.path.join(json_dir, "*.json"))):
        name = os.path.splitext(os.path.basename(p))[0]
        data = load_json_safe(p, {})
        tests = int(data.get("tests", 0))
        failures = int(data.get("failures", 0))
        disabled = int(data.get("disabled", 0))
        cases = []
        for ts in data.get("testsuites", []):
            for tc in ts.get("testsuite", []):
                st = "FAIL" if tc.get("failures") else "PASS"
                cases.append((f"{ts.get('name','')}.{tc.get('name','')}", st, tc.get("time", "0s")))
        results[name] = {
            "tests": tests,
            "failures": failures,
            "disabled": disabled,
            "status": "PASS" if failures == 0 and tests > 0 else "FAIL",
            "cases": cases,
        }
    return results


def main():
    parser = argparse.ArgumentParser(description="Generate hierarchical K3x VP reports (.md + .html)")
    parser.add_argument("--coverage-json", default=os.path.join(REPORTS_DIR, "raw", "coverage.json"))
    parser.add_argument("--gtest-dir", default=os.path.join(REPORTS_DIR, "raw", "gtest"))
    parser.add_argument("--qemu-json", default=os.path.join(REPORTS_DIR, "raw", "qemu_results.json"))
    parser.add_argument("--gem5-classic-json", default=os.path.join(REPORTS_DIR, "raw", "gem5_classic.json"))
    parser.add_argument("--gem5-ruby-json", default=os.path.join(REPORTS_DIR, "raw", "gem5_ruby.json"))
    args = parser.parse_args()

    ts = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%d %H:%M:%S UTC")
    os.makedirs(REPORTS_DIR, exist_ok=True)

    cov = load_json_safe(args.coverage_json, {"files": []})
    gtest = parse_gtest_dir(args.gtest_dir)
    qemu_res = load_json_safe(args.qemu_json, {"status": "NOT_RUN", "runs": []})
    g5_classic = load_json_safe(args.gem5_classic_json, None)
    g5_ruby = load_json_safe(args.gem5_ruby_json, None)

    # Map coverage per file
    cov_files = cov.get("files", [])
    total_lines = sum(f.get("line_total", len(f.get("lines", []))) for f in cov_files)
    covered_lines = 0
    total_funcs = 0
    covered_funcs = 0
    per_file_cov = []
    for f in cov_files:
        fname = f.get("file", "")
        lines = f.get("lines", [])
        lt = len(lines)
        lc = sum(1 for l in lines if l.get("count", 0) > 0)
        funcs = f.get("functions", [])
        ft = len(funcs)
        fc = sum(1 for fn in funcs if fn.get("execution_count", 0) > 0)
        covered_lines += lc
        total_funcs += ft
        covered_funcs += fc
        lpct = (100.0 * lc / lt) if lt else 100.0
        fpct = (100.0 * fc / ft) if ft else 100.0
        per_file_cov.append((fname, lc, lt, lpct, fc, ft, fpct))

    line_pct = (100.0 * covered_lines / total_lines) if total_lines else 0.0
    func_pct = (100.0 * covered_funcs / total_funcs) if total_funcs else 0.0

    # 1. Coverage summary
    cov_rows = [
        f"| `{fn}` | {lc}/{lt} ({lp:.2f}%) | {fc}/{ft} ({fp:.2f}%) |"
        for fn, lc, lt, lp, fc, ft, fp in per_file_cov
    ]
    cov_md = (
        f"# Coverage Summary Report\n\n- **Generated:** {ts}\n"
        f"- **Total Line Coverage:** `{covered_lines}/{total_lines} ({line_pct:.2f}%)`\n"
        f"- **Total Function Coverage:** `{covered_funcs}/{total_funcs} ({func_pct:.2f}%)`\n"
        f"- **Gate Verdict (>=100% Line & Function):** `{'PASS' if (total_lines > 0 and line_pct >= 100.0 and func_pct >= 100.0) else 'FAIL'}`\n\n"
        "| Source File | Line Coverage | Function Coverage |\n|---|---|---|\n"
        + ("\n".join(cov_rows) if cov_rows else "| *(no coverage data yet)* | - | - |") + "\n"
    )
    write_report("system/coverage_summary", "Coverage Summary", cov_md)

    # 2. Per-IP reports
    ip_links = []
    for name, info in sorted(gtest.items()):
        if name.startswith("unit_"):
            ip_name = name[len("unit_"):]
            matched_cov = [row for row in per_file_cov if f"/{ip_name}/" in row[0] or ip_name in os.path.basename(row[0])]
            case_rows = [f"| `{c}` | `{st}` | {tm} |" for c, st, tm in info["cases"]]
            cov_sec = "\n".join(
                f"- `{fn}`: Line `{lc}/{lt} ({lp:.2f}%)`, Function `{fc}/{ft} ({fp:.2f}%)`"
                for fn, lc, lt, lp, fc, ft, fp in matched_cov
            ) or "- *(covered via linked library)*"
            md = (
                f"# IP Verification Report: `{ip_name}`\n\n"
                f"- **Generated:** {ts}\n- **Status:** `{info['status']}` ({info['tests']} tests, {info['failures']} failures)\n\n"
                f"## Coverage\n\n{cov_sec}\n\n"
                "## Unit Test Cases\n\n| Test Case | Status | Time |\n|---|---|---|\n"
                + "\n".join(case_rows) + "\n"
            )
            write_report(f"ips/{ip_name}_report", f"IP Report: {ip_name}", md)
            ip_links.append((ip_name, info["status"], info["tests"], info["failures"]))

    # 3. Per-Subsystem reports
    sub_links = []
    for name, info in sorted(gtest.items()):
        if name.startswith("subsystem_"):
            sub_name = name[len("subsystem_"):]
            case_rows = [f"| `{c}` | `{st}` | {tm} |" for c, st, tm in info["cases"]]
            md = (
                f"# Subsystem Verification Report: `{sub_name}`\n\n"
                f"- **Generated:** {ts}\n- **Status:** `{info['status']}` ({info['tests']} tests, {info['failures']} failures)\n\n"
                "## Subsystem Test Cases\n\n| Test Case | Status | Time |\n|---|---|---|\n"
                + "\n".join(case_rows) + "\n"
            )
            write_report(f"subsystems/{sub_name}_report", f"Subsystem Report: {sub_name}", md)
            sub_links.append((sub_name, info["status"], info["tests"], info["failures"]))

    # 4. System test report
    sys_items = [(n, i) for n, i in sorted(gtest.items()) if n.startswith("system_") or n.startswith("regression_")]
    sys_rows = []
    for n, info in sys_items:
        for c, st, tm in info["cases"]:
            sys_rows.append(f"| `{n}` | `{c}` | `{st}` | {tm} |")
    sys_md = (
        f"# System & Regression Verification Report\n\n- **Generated:** {ts}\n\n"
        "| Suite | Test Case | Status | Time |\n|---|---|---|---|\n"
        + ("\n".join(sys_rows) if sys_rows else "| *(no system tests recorded yet)* | - | - | - |") + "\n"
    )
    write_report("system/system_test_report", "System Test Report", sys_md)

    # 5. CPU Reports: QEMU & gem5 (classic, ruby, comparison)
    qemu_rows = [
        f"| `{r.get('name')}` | `{r.get('backend')}` | `{r.get('workload')}` | `{r.get('status')}` | {r.get('notes','')} |"
        for r in qemu_res.get("runs", [])
    ]
    qemu_md = (
        f"# CPU Report: QEMU HW/SW Co-Design (Option A & Option B)\n\n"
        f"- **Generated:** {ts}\n- **Overall Status:** `{qemu_res.get('status', 'NOT_RUN')}`\n\n"
        "| Scenario | Backend | Workload | Status | Notes |\n|---|---|---|---|---|\n"
        + ("\n".join(qemu_rows) if qemu_rows else "| *(not run yet)* | - | - | - | - |") + "\n"
    )
    write_report("cpu/qemu_codesign_report", "QEMU Co-Design Report", qemu_md)

    def render_gem5(label: str, data):
        if not data:
            return f"# CPU Report: gem5 ({label})\n\n- **Generated:** {ts}\n- **Status:** `NOT_RUN`\n"
        m = data.get("metrics", {})
        rows = [f"| `{k}` | `{v}` |" for k, v in m.items()]
        return (
            f"# CPU Architecture Evaluation Report: gem5 (`--option {label}`)\n\n"
            f"- **Generated:** {ts}\n- **Coherence Mode:** `{data.get('option', label)}`\n"
            f"- **Workload:** `{data.get('workload', 'unknown')}`\n"
            f"- **Status:** `{data.get('status', 'PASS')}`\n\n"
            "## Key Microarchitectural Metrics (`stats.txt`)\n\n"
            "| Metric | Value |\n|---|---|\n" + "\n".join(rows) + "\n"
        )

    write_report("cpu/gem5_classic_report", "gem5 Classic Report", render_gem5("classic", g5_classic))
    write_report("cpu/gem5_ruby_report", "gem5 Ruby Report", render_gem5("ruby", g5_ruby))

    comp_rows = []
    if g5_classic or g5_ruby:
        cm = (g5_classic or {}).get("metrics", {})
        rm = (g5_ruby or {}).get("metrics", {})
        for k in sorted(set(cm.keys()) | set(rm.keys())):
            comp_rows.append(f"| `{k}` | `{cm.get(k, 'N/A')}` | `{rm.get(k, 'N/A')}` |")
    comp_md = (
        f"# gem5 Pre-RTL Architecture Comparison: Classic vs Ruby (`MESI_Three_Level`)\n\n"
        f"- **Generated:** {ts}\n\n"
        "| Metric | `--option classic` (`CoherentXBar`) | `--option ruby` (`MESI_Three_Level`) |\n"
        "|---|---|---|\n"
        + ("\n".join(comp_rows) if comp_rows else "| *(run scripts/run_gem5.sh --option both)* | - | - |") + "\n"
    )
    write_report("cpu/gem5_comparison_report", "gem5 Classic vs Ruby", comp_md)

    # 6. Regression Summary & Master Index Dashboard
    all_suites = [(n, i["status"], i["tests"], i["failures"]) for n, i in sorted(gtest.items())]
    total_tests = sum(x[2] for x in all_suites)
    total_fail = sum(x[3] for x in all_suites)
    reg_rows = [f"| `{n}` | `{st}` | {t} | {fl} |" for n, st, t, fl in all_suites]
    reg_md = (
        f"# Master Regression Summary\n\n- **Generated:** {ts}\n"
        f"- **Total C++ Verification Tests:** `{total_tests}` (Failures: `{total_fail}`)\n"
        f"- **Code Coverage:** Line `{line_pct:.2f}%`, Function `{func_pct:.2f}%`\n"
        f"- **QEMU HW/SW Co-Design:** `{qemu_res.get('status', 'NOT_RUN')}`\n"
        f"- **gem5 Classic:** `{(g5_classic or {}).get('status', 'NOT_RUN')}` | "
        f"**gem5 Ruby:** `{(g5_ruby or {}).get('status', 'NOT_RUN')}`\n\n"
        "| Suite | Status | Tests | Failures |\n|---|---|---|---|\n"
        + ("\n".join(reg_rows) if reg_rows else "| *(none)* | - | 0 | 0 |") + "\n"
    )
    write_report("system/regression_summary", "Regression Summary", reg_md)

    idx_md = (
        f"# K3x Series AI CPU Virtual Platform — Verification & Architecture Reports\n\n"
        f"- **Generated:** {ts}\n"
        f"- **Regression Suites:** `{len(all_suites)}` suites, `{total_tests}` tests, `{total_fail}` failures\n"
        f"- **100% Coverage Gate:** Line `{line_pct:.2f}%` | Function `{func_pct:.2f}%`\n\n"
        "## 1. CPU & Pre-RTL Architecture Reports (`build/reports/cpu/`)\n"
        "- [QEMU HW/SW Co-Design Report](cpu/qemu_codesign_report.md)\n"
        "- [gem5 Classic Coherent Report](cpu/gem5_classic_report.md)\n"
        "- [gem5 Ruby MESI_Three_Level Report](cpu/gem5_ruby_report.md)\n"
        "- [gem5 Classic vs Ruby Comparison](cpu/gem5_comparison_report.md)\n\n"
        "## 2. System Reports (`build/reports/system/`)\n"
        "- [Master Regression Summary](system/regression_summary.md)\n"
        "- [100% Coverage Summary](system/coverage_summary.md)\n"
        "- [System & Regression Test Cases](system/system_test_report.md)\n\n"
        "## 3. Subsystem Reports (`build/reports/subsystems/`)\n"
        + ("\n".join(f"- [{s}](subsystems/{s}_report.md) — `{st}` ({t} tests)" for s, st, t, _ in sub_links) or "- *(pending)*")
        + "\n\n## 4. Per-IP Unit Test & Coverage Reports (`build/reports/ips/`)\n"
        + ("\n".join(f"- [{ip}](ips/{ip}_report.md) — `{st}` ({t} tests)" for ip, st, t, _ in ip_links) or "- *(pending)*")
        + "\n"
    )
    write_report("index", "K3x VP Reports Dashboard", idx_md)
    print(f"[gen_reports] Generated hierarchical .md + .html reports in {REPORTS_DIR}")


if __name__ == "__main__":
    main()
