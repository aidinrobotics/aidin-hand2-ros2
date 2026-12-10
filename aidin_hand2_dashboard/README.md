[← AIDIN Hand Gen2 ROS 2](../README.md) | English | [한국어](README.ko.md)

# aidin_hand2_dashboard

The `aidin_hand2_dashboard` package provides a browser dashboard for diagnostics and logs from both
robot hands, hand operations, controller switching and parameter changes.

## Provided components

| Name | Role | Documentation |
|---|---|---|
| `aidin_hand2_dashboard` node | Status and operation screen for both robot hands | [Web dashboard](../docs/en/18_dashboard.md) |
| [`dashboard.launch.py`](launch/dashboard.launch.py) | Attach the dashboard to a running system | [Start](../docs/en/18_dashboard.md#1-run) |

## Related documentation

- [Operating state control](../docs/en/08_hand_operation.md): Run, stop, homing and fault recovery
- [Control modes and commands](../docs/en/09_commands.md): Commands and settings for each controller
- [Web dashboard](../docs/en/18_dashboard.md): Startup, connection addresses and network settings
