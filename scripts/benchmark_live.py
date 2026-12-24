#!/usr/bin/env python3
"""Measure live-position GET latency without changing motor state.

Host-side measurement utility, not an embedded or Android performance test.
Only GET /api/v1/live is issued. Does not attempt parallel requests.
"""
import argparse
import csv
import json
from pathlib import Path
import statistics
import time
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen


def percentile(values, fraction):
    if not values:
        return float('nan')
    ordered = sorted(values)
    index = (len(ordered) - 1) * fraction
    low, high = int(index), min(len(ordered) - 1, int(index) + 1)
    return ordered[low] + (ordered[high] - ordered[low]) * (index - low)


def extract_position(raw):
    parsed = json.loads(raw)
    if not isinstance(parsed, dict) or parsed.get('ok') is not True:
        raise ValueError('Invalid /live response (ok must be true)')
    value = parsed.get('position_deg')
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError('Position is not numeric')
    angle = float(value)
    if not -1e6 < angle < 1e6:
        raise ValueError('Position is nonfinite or out of expected numeric range')
    return angle


def main():
    parser = argparse.ArgumentParser(description='Sequential 4-Hz HTTP live-position benchmark')
    parser.add_argument('host', help='Device hostname/IP, e.g. 192.168.178.101')
    parser.add_argument('--samples', type=int, default=80)
    parser.add_argument('--interval', type=float, default=0.25,
                        help='Minimum time between request STARTS (s)')
    parser.add_argument('--timeout', type=float, default=1.8, help='HTTP timeout in seconds')
    parser.add_argument('--csv', help='Optional path for timestamp, latency and error log')
    args = parser.parse_args()
    if args.samples < 1 or args.samples > 10000 or args.interval < 0.05 or args.timeout < 0.05:
        parser.error('Use 1..10000 samples and interval/timeout >= 0.05 seconds')
    address = args.host.strip().rstrip('/')
    if not address.startswith(('http://', 'https://')):
        address = 'http://' + address
    if 'api/v1/' in address or address.endswith('/live'):
        parser.error('Pass device host/root URL, not a specific API endpoint')
    url = address + '/api/v1/live'
    records = []
    elapsed = []
    start = time.monotonic()
    print(f'GET {url} | {args.samples} samples | min interval {args.interval:.3f}s | timeout {args.timeout:.1f}s')
    for i in range(args.samples):
        begun = time.monotonic()
        wall = time.strftime('%Y-%m-%dT%H:%M:%S%z')
        error = ''
        position = ''
        try:
            request = Request(url, headers={'Cache-Control': 'no-cache'})
            with urlopen(request, timeout=args.timeout) as response:
                position = extract_position(response.read(1024))
        except (HTTPError, URLError, TimeoutError, ValueError, json.JSONDecodeError, OSError) as exc:
            error = f'{type(exc).__name__}: {exc}'
        duration = (time.monotonic() - begun) * 1000
        if not error:
            elapsed.append(duration)
        records.append((i + 1, wall, round(duration, 2), position, error))
        if error:
            print(f'  {i + 1}: FAILED after {duration:.0f} ms: {error}')
        remaining = args.interval - (time.monotonic() - begun)
        if remaining > 0 and i < args.samples - 1:
            time.sleep(remaining)
    total = time.monotonic() - start
    failures = len(records) - len(elapsed)
    print(f'Finished in {total:.2f}s | {len(elapsed)}/{len(records)} good | '
          f'{failures} failures | {len(records) / max(total, 0.0001):.2f} requests/s')
    if elapsed:
        print(f'Latency ms: min={min(elapsed):.1f}, avg={statistics.mean(elapsed):.1f}, '
              f'p50={percentile(elapsed, .5):.1f}, '
              f'p95={percentile(elapsed, .95):.1f}, max={max(elapsed):.1f}')
    if args.csv:
        target = Path(args.csv)
        with target.open('w', newline='', encoding='utf-8') as output:
            writer = csv.writer(output)
            writer.writerow(('sample', 'timestamp_local', 'latency_ms', 'position_deg', 'error'))
            writer.writerows(records)
        print(f'CSV written: {target}')
    return 1 if failures else 0


if __name__ == '__main__':
    raise SystemExit(main())
