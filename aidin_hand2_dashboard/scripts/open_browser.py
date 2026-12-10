#!/usr/bin/env python3
# Copyright (c) AIDIN ROBOTICS Inc.
# SPDX-License-Identifier: Apache-2.0
"""Open the local desktop browser after the dashboard starts listening."""
import argparse
import os
import time
import urllib.error
import urllib.request
import webbrowser


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--address', required=True)
    parser.add_argument('--port', type=int, required=True)
    args = parser.parse_args()
    host = '127.0.0.1' if args.address == '0.0.0.0' else args.address
    url = f'http://{host}:{args.port}'
    if not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY')):
        print(f'No desktop session; open {url} in a browser.', flush=True)
        return
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        try:
            with opener.open(url, timeout=1) as response:
                ready = response.status == 200
            if ready:
                try:
                    opened = webbrowser.open(url, new=2)
                except webbrowser.Error:
                    opened = False
                if not opened:
                    print(f'Could not open the default browser; open {url} manually.', flush=True)
                return
        except (urllib.error.URLError, OSError):
            pass
        time.sleep(0.2)
    print(f'Dashboard did not become ready within 15 s; open {url} after it starts.', flush=True)


if __name__ == '__main__':
    main()
