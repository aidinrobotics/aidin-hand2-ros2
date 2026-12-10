# Dashboard integration tests

The integration fixture uses ROS domain 177 and localhost, starts no hardware component, and stops
its processes after the test. It needs Python `websockets`, `playwright`, and a Chromium executable.

From the workspace root:

```bash
source install/setup.bash
colcon test --packages-select aidin_hand2_dashboard
colcon test-result --test-result-base build/aidin_hand2_dashboard
DASHBOARD_CHROME=/path/to/chromium python3 src/aidin-hand2-ros2/aidin_hand2_dashboard/test/integration.py
```

The integration test exercises services, the Home action, named poses, atomic parameter rejection,
controller chaining, stale diagnostics, log saving and the browser layout. Screenshots, process logs
and CPU/traffic measurements go to `/tmp/aidin-dashboard-test`, or `DASHBOARD_TEST_OUTPUT` if set.
