#!/usr/bin/env python3
"""Dashboard fixture. Run only on an isolated ROS_DOMAIN_ID; never with robot bringup."""
import time
import rclpy
from rclpy.node import Node
from rclpy.action import ActionServer
from rclpy.callback_groups import ReentrantCallbackGroup
from rclpy.executors import MultiThreadedExecutor
from rclpy.qos import QoSProfile, DurabilityPolicy
from rcl_interfaces.msg import SetParametersResult
from aidin_hand2_msgs.msg import Diagnostics, ActuatorHealth, ControllerConfig
from aidin_hand2_msgs.action import Home
from controller_manager_msgs.srv import ListControllers, SwitchController
from controller_manager_msgs.msg import ControllerState, ChainConnection
from sensor_msgs.msg import JointState
from std_msgs.msg import String
from std_srvs.srv import Trigger

CONTROLLERS = ['joint_position_controller', 'joint_impedance_controller',
               'actuator_position_controller', 'actuator_effort_controller']


class FakeHand(Node):
    def __init__(self):
        super().__init__('left_hand_control')
        self.lifecycle = 1
        self.homing = 0
        self.active = CONTROLLERS[0]
        self.chained = False
        self.quiet = False
        self.fault = False
        self.home_fail = False
        self.error_code = 507
        self.cycles = 0
        self.poses = 0
        self.group = ReentrantCallbackGroup()
        self.declare_parameter('max_effort', [1000.0] * 16)
        self.declare_parameter('workspace_clamp', 'nearest')
        self.declare_parameter('joint_position.filter_enabled', True)
        self.declare_parameter('joint_position.cutoff_freq', 10.0)
        self.declare_parameter('joint_position.deadband', 0.000873)
        self.declare_parameter('joint_impedance.stiffness', [0.5] * 16)
        self.declare_parameter('joint_impedance.filter_enabled', True)
        self.declare_parameter('joint_impedance.cutoff_freq', 10.0)
        self.add_on_set_parameters_callback(self.validate)
        self.diag = self.create_publisher(Diagnostics, '/left_diagnostics_broadcaster/hand_diagnostics', 1)
        transient = QoSProfile(depth=1, durability=DurabilityPolicy.TRANSIENT_LOCAL)
        self.config = self.create_publisher(ControllerConfig, '/left_controller_config_broadcaster/controller_config', transient)
        self.description = self.create_publisher(String, '/robot_description', transient)
        self.description.publish(String(data='''<robot name="fixture"><ros2_control name="left_hand_control"><hardware>
          <param name="connection_mode">tactile_included</param><param name="auto_home">false</param>
          <param name="actuator_safety_policy">safe</param><param name="tactile_safety_policy">safe</param>
          </hardware></ros2_control></robot>'''))
        for op in ['run', 'stop', 'clear_fault', 'fixture_chain', 'fixture_fault', 'fixture_quiet', 'fixture_home_fail']:
            self.create_service(Trigger, '~/'+op, lambda req, res, op=op: self.operation(op, res), callback_group=self.group)
        self.create_service(ListControllers, '/controller_manager/list_controllers', self.list_controllers, callback_group=self.group)
        self.create_service(SwitchController, '/controller_manager/switch_controller', self.switch, callback_group=self.group)
        self.home_action = ActionServer(self, Home, '~/home', self.home, callback_group=self.group)
        for name in CONTROLLERS[:2]:
            self.create_subscription(JointState, '/left_'+name+'/cmd', self.pose, 1)
        self.create_timer(0.05, self.publish)
        self.get_logger().info('Dashboard fixture connected')

    def validate(self, params):
        for param in params:
            if param.name.endswith('cutoff_freq') and param.value > 100:
                return SetParametersResult(successful=False, reason='Fixture cutoff must be at most 100 Hz')
        return SetParametersResult(successful=True)

    def operation(self, op, response):
        if op == 'run':
            self.lifecycle = 2
        elif op == 'stop':
            self.lifecycle = 1
        elif op == 'clear_fault':
            self.fault = False
            self.lifecycle = 1
        elif op == 'fixture_chain':
            self.chained = not self.chained
        elif op == 'fixture_home_fail':
            self.home_fail = not self.home_fail
        elif op == 'fixture_fault':
            self.error_code = 507
            self.fault = not self.fault
            self.lifecycle = 3 if self.fault else 1
            if self.fault:
                # The SDK follows the first line with a Diagnostics block
                self.get_logger().error(
                    '[E507] actuator error limit reached: thumb_actuator0\n--- Diagnostics ---\nalert  Error')
        elif op == 'fixture_quiet':
            self.quiet = not self.quiet
        response.success = True
        response.message = op + ' accepted'
        self.get_logger().info(response.message)
        return response

    def home(self, goal):
        self.homing = 2
        self.get_logger().info('Homing started')
        time.sleep(0.6)
        if self.home_fail:
            self.homing = 3
            self.lifecycle = 3
            self.fault = True
            self.error_code = 504
            self.get_logger().error('[E504] homing enable timed out: thumb_actuator0')
            goal.abort()
            return Home.Result(success=False, message='Homing enable timed out', error_code=504)
        self.homing = 1
        goal.succeed()
        self.get_logger().info('Homing done')
        return Home.Result(success=True, message='Homing done', error_code=0)

    def list_controllers(self, request, response):
        for name in CONTROLLERS:
            response.controller.append(ControllerState(name='left_'+name, state='active' if name == self.active else 'inactive', is_chainable=True, is_chained=self.chained and name == self.active))
        for name in ['hand_state_broadcaster','diagnostics_broadcaster','controller_config_broadcaster']:
            response.controller.append(ControllerState(name='left_'+name, state='active'))
        if self.chained:
            response.controller.append(ControllerState(name='customer_controller', state='active', chain_connections=[ChainConnection(name='left_'+self.active)]))
        return response

    def switch(self, request, response):
        assert request.strictness == SwitchController.Request.STRICT
        assert all(name.startswith('left_') and name[5:] in CONTROLLERS for name in request.activate_controllers + request.deactivate_controllers)
        if not self.chained and len(request.activate_controllers) == 1:
            self.active = request.activate_controllers[0][5:]
            response.ok = True
        return response

    def pose(self, message):
        assert len(message.name) == len(message.position) == 16
        assert message.name[0] == 'left_thumb_joint0'
        self.poses += 1
        self.get_logger().info(f'Fixture received pose {self.poses}: thumb={message.position[0]:.6f}')

    def publish(self):
        self.cycles += 25
        if not self.quiet:
            d = Diagnostics(lifecycle=self.lifecycle, homing_state=self.homing, alert=2 if self.fault else 0, error_code=self.error_code if self.fault else 0)
            d.header.stamp = self.get_clock().now().to_msg()
            d.actuator_health = [ActuatorHealth(enabled=self.lifecycle == 2) for _ in range(16)]
            if self.fault:
                d.actuator_health[0].issue = 5 if self.error_code == 504 else 3
                d.actuator_health[0].actuator_error_code = 0x2310
            d.comms_health.receive_status = [1]*12
            d.comms_health.receive_interval_ms = [2.0]*4+[10.0]*8
            d.comms_health.transmit_status = [1 if self.lifecycle == 2 else 0]
            d.comms_health.transmit_interval_ms = [2.0]
            d.loop_health.cycles = self.cycles
            d.loop_health.period_ms = 2.0
            d.loop_health.compute_ms = 0.214
            self.diag.publish(d)
        if self.cycles % 500:
            return
        c = ControllerConfig()
        c.max_effort = self.get_parameter('max_effort').value
        c.workspace_clamp = int(self.get_parameter('workspace_clamp').value == 'nearest')
        for group in ['joint_position', 'joint_impedance']:
            target = getattr(c, group)
            target.filter_enabled = self.get_parameter(group+'.filter_enabled').value
            target.cutoff_freq = self.get_parameter(group+'.cutoff_freq').value
        c.joint_position.deadband = self.get_parameter('joint_position.deadband').value
        c.joint_impedance.stiffness = self.get_parameter('joint_impedance.stiffness').value
        self.config.publish(c)


def main():
    rclpy.init()
    hand = FakeHand()
    model = Node('left_diagnostics_broadcaster')
    model.declare_parameter('hand_model', 'gen2')
    executor = MultiThreadedExecutor(num_threads=2)
    executor.add_node(hand)
    executor.add_node(model)
    try:
        executor.spin()
    except KeyboardInterrupt:
        pass
    finally:
        executor.shutdown()
        hand.destroy_node()
        model.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
