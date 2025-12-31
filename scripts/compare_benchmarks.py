#!/usr/bin/env python3
"""
Compare Google Benchmark results across different configurations.

Usage:
    python scripts/compare_benchmarks.py build/gcc-o3-native/benchmarks.json build/clang-o3-native/benchmarks.json
    python scripts/compare_benchmarks.py build/*/benchmarks.json  # Compare all
"""

import argparse
import json
import sys
from pathlib import Path
from typing import Any, Dict, List, Tuple
from dataclasses import dataclass
from collections import defaultdict


@dataclass
class BenchmarkResult:
    """Single benchmark result."""
    name: str
    time_unit: str
    real_time: float
    cpu_time: float
    iterations: int
    size: int = 0
    intervals: int = 0
    lines: int = 0

    @classmethod
    def from_json(cls, data: Dict[str, Any]) -> "BenchmarkResult":
        name = data["name"]
        time_unit = data["time_unit"]
        real_time = data["real_time"]
        cpu_time = data["cpu_time"]
        iterations = data["iterations"]

        size = int(data.get("counters", {}).get("size", 0))
        intervals = int(data.get("counters", {}).get("intervals", 0))
        lines = int(data.get("counters", {}).get("lines", 0))

        return cls(name, time_unit, real_time, cpu_time, iterations, size, intervals, lines)


def load_benchmark_results(path: Path) -> List[BenchmarkResult]:
    """Load benchmark results from JSON file."""
    with open(path) as f:
        data = json.load(f)

    results = []
    for benchmark in data.get("benchmarks", []):
        # Skip aggregate benchmarks
        if benchmark.get("run_type") in ("aggregate", "none"):
            continue
        results.append(BenchmarkResult.from_json(benchmark))

    return results


def extract_preset_name(path: Path) -> str:
    """Extract preset name from build directory path."""
    # Path format: build/<preset-name>/benchmarks.json
    parts = path.parent.parent.parts
    if "build" in parts:
        idx = parts.index("build")
        if idx + 1 < len(parts):
            return parts[idx + 1]
    return path.parent.name


def format_time(time: float, unit: str) -> str:
    """Format time for display."""
    if unit == "ns":
        return f"{time:.2f} ns"
    elif unit == "us":
        return f"{time:.2f} µs"
    elif unit == "ms":
        return f"{time:.2f} ms"
    elif unit == "s":
        return f"{time:.4f} s"
    return f"{time:.2f} {unit}"


def format_speedup(speedup: float) -> str:
    """Format speedup for display."""
    color = ""
    if speedup > 1.0:
        color = "\033[32m"  # Green
    elif speedup < 1.0:
        color = "\033[31m"  # Red
    return f"{color}{speedup:+.2%}\033[0m"


def compare_benchmarks(
    results_list: List[Tuple[str, List[BenchmarkResult]]]
) -> None:
    """Compare benchmarks across configurations."""
    # Group by benchmark name
    benchmarks_by_name: Dict[str, Dict[str, BenchmarkResult]] = defaultdict(dict)

    for preset_name, results in results_list:
        for result in results:
            benchmarks_by_name[result.name][preset_name] = result

    # Get all preset names and sort them
    all_presets = list(next(iter(benchmarks_by_name.values())).keys())
    all_presets.sort()

    # Print header
    preset_width = max(20, max(len(p) for p in all_presets))
    header = f"{'Benchmark':<40} |"
    for preset in all_presets:
        header += f" {preset:<{preset_width}} |"
    print("=" * len(header))
    print(header)
    print("=" * len(header))

    # Print comparisons
    for benchmark_name in sorted(benchmarks_by_name.keys()):
        presets_data = benchmarks_by_name[benchmark_name]

        # Get baseline (first preset) for speedup calculation
        baseline_preset = all_presets[0]
        baseline_result = presets_data.get(baseline_preset)

        row = f"{benchmark_name:<40} |"

        for preset in all_presets:
            if preset in presets_data:
                result = presets_data[preset]
                time_str = format_time(result.cpu_time, result.time_unit)
                row += f" {time_str:<{preset_width}} |"
            else:
                row += f" {'N/A':<{preset_width}} |"

        print(row)

        # Print speedup row
        if baseline_result and len(all_presets) > 1:
            speedup_row = f"{'  (speedup)':<40} |"
            for preset in all_presets:
                if preset in presets_data and preset != baseline_preset:
                    result = presets_data[preset]
                    speedup = baseline_result.cpu_time / result.cpu_time
                    speedup_str = format_speedup(speedup)
                    speedup_row += f" {speedup_str:<{preset_width}} |"
                elif preset == baseline_preset:
                    speedup_row += f" {'(baseline)':<{preset_width}} |"
                else:
                    speedup_row += f" {'N/A':<{preset_width}} |"
            print(speedup_row)

        print("-" * len(header))

    # Print summary statistics
    print("\n" + "=" * 80)
    print("SUMMARY - Geometric Mean Speedup vs Baseline")
    print("=" * 80)

    baseline_preset = all_presets[0]

    for preset in all_presets[1:]:
        if preset == baseline_preset:
            continue

        # Calculate geometric mean speedup
        speedups = []
        for benchmark_name, presets_data in benchmarks_by_name.items():
            if baseline_preset in presets_data and preset in presets_data:
                baseline_time = presets_data[baseline_preset].cpu_time
                preset_time = presets_data[preset].cpu_time
                speedups.append(baseline_time / preset_time)

        if speedups:
            import math
            geo_mean = math.prod(speedups) ** (1.0 / len(speedups))
            print(f"{preset:<30}: {format_speedup(geo_mean)} (geometric mean over {len(speedups)} benchmarks)")


def print_detailed_comparison(
    results_list: List[Tuple[str, List[BenchmarkResult]]]
) -> None:
    """Print detailed comparison for each benchmark."""
    preset_width = 25

    for preset_name, results in results_list:
        print(f"\n{'=' * 100}")
        print(f"{preset_name:^100}")
        print(f"{'=' * 100}")
        print(f"{'Benchmark':<40} | {'Time':<12} | {'CPU':<12} | {'Iter':<10}")
        print("-" * 100)

        for result in results:
            time_str = format_time(result.real_time, result.time_unit)
            cpu_str = format_time(result.cpu_time, result.time_unit)
            iter_str = f"{result.iterations:,}"
            print(f"{result.name:<40} | {time_str:<12} | {cpu_str:<12} | {iter_str:<10}")


def main():
    parser = argparse.ArgumentParser(
        description="Compare Google Benchmark results across configurations"
    )
    parser.add_argument(
        "files",
        nargs="+",
        type=Path,
        help="Benchmark JSON files to compare (can use globs: build/*/benchmarks.json)",
    )
    parser.add_argument(
        "-d",
        "--detailed",
        action="store_true",
        help="Print detailed results for each configuration",
    )
    parser.add_argument(
        "-b",
        "--baseline",
        type=str,
        help="Preset name to use as baseline (default: first in alphabetical order)",
    )

    args = parser.parse_args()

    # Load all benchmark results
    results_list = []
    for file_path in args.files:
        if not file_path.exists():
            print(f"Warning: {file_path} does not exist, skipping", file=sys.stderr)
            continue

        preset_name = extract_preset_name(file_path)
        results = load_benchmark_results(file_path)
        if results:
            results_list.append((preset_name, results))
            print(f"Loaded {len(results)} benchmarks from {preset_name}", file=sys.stderr)
        else:
            print(f"Warning: No benchmarks found in {file_path}", file=sys.stderr)

    if not results_list:
        print("Error: No benchmark results loaded", file=sys.stderr)
        sys.exit(1)

    # Sort by preset name for consistent ordering
    results_list.sort(key=lambda x: x[0])

    if args.detailed:
        print_detailed_comparison(results_list)
    else:
        compare_benchmarks(results_list)


if __name__ == "__main__":
    main()
