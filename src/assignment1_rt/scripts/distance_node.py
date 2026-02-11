#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
import math
from turtlesim.msg import Pose
from geometry_msgs.msg import Twist
from std_msgs.msg import Float32
from assignment1_rt.srv import SetDistanceThreshold

# State Definitions
STATE_IDLE = 0
STATE_STOPPING = 1
STATE_TURNING = 2
STATE_MOVING = 3

class DistanceNode(Node):
    def __init__(self):
        super().__init__('distance_node')

        # Initialize pose variables
        self.pose_t1 = None
        self.pose_t2 = None
        
        # State Machine Variables
        self.state = STATE_IDLE
        self.state_start_time = 0.0
        self.active_turtle_pub = None # Publisher for the turtle currently avoiding
        self.active_turtle_name = ""
        self.recovery_speed = 1.0 # Default recovery speed

        self.recovery_speed = 1.0 # Default recovery speed
        self.collision_threshold = 1.0 # Default collision threshold

        # Service
        self.srv = self.create_service(SetDistanceThreshold, 'set_distance_threshold', self.set_distance_threshold_callback)

        # Subscribers
        self.subscription_t1 = self.create_subscription(
            Pose, '/turtle1/pose', self.listener_callback_t1, 10)
        self.subscription_t2 = self.create_subscription(
            Pose, '/turtle2/pose', self.listener_callback_t2, 10)

        # Publishers
        self.dist_publisher = self.create_publisher(Float32, '/turtle_distance', 10)
        self.cmd_vel_pub_t1 = self.create_publisher(Twist, '/turtle1/cmd_vel', 10)
        self.cmd_vel_pub_t2 = self.create_publisher(Twist, '/turtle2/cmd_vel', 10)

        # Timer
        self.timer = self.create_timer(0.05, self.control_logic)
        self.get_logger().info('Distance Node (State Machine) started.')

    def set_distance_threshold_callback(self, request, response):
        if request.action == "increase":
            self.collision_threshold += abs(request.value)
            self.get_logger().info(f'Threshold increased to {self.collision_threshold}')
        elif request.action == "decrease":
            self.collision_threshold -= abs(request.value)
            self.get_logger().info(f'Threshold decreased to {self.collision_threshold}')
        else:
            self.get_logger().warn('Invalid action received. Use "increase" or "decrease".')
            response.success = False
            return response
        
        response.success = True
        return response

    def listener_callback_t1(self, msg):
        self.pose_t1 = msg
        self.check_and_trigger_avoidance()

    def listener_callback_t2(self, msg):
        self.pose_t2 = msg
        self.check_and_trigger_avoidance()

    def trigger_avoidance(self, publisher, turtle_name, current_velocity):
        if self.state != STATE_IDLE:
            return

        self.state = STATE_STOPPING
        self.state_start_time = self.get_clock().now().nanoseconds / 1e9
        self.active_turtle_pub = publisher
        self.active_turtle_name = turtle_name
        
        # Calculate Recovery Speed (50% of current speed)
        # Ensure a minimum speed to avoid getting stuck if collision happened at very low speed
        self.recovery_speed = max(abs(current_velocity) * 0.5, 0.1)
        
        self.get_logger().warn(f'{turtle_name} collision detected! Stopping, then turning 180 degrees. Recovery Speed: {self.recovery_speed:.2f}')

    def check_wall_collision(self, pose):
        WALL_COLLISION_RADIUS = 1.0
        LOWER_LIMIT = WALL_COLLISION_RADIUS
        UPPER_LIMIT = 11.0 - WALL_COLLISION_RADIUS
        
        # Current Orientation components
        idx = math.cos(pose.theta)
        idy = math.sin(pose.theta)
        
        # Tolerance for direction check
        TOLERANCE = 0.1
        
        # Right Wall (x > 10.0) and Moving Right
        if pose.x > UPPER_LIMIT and idx > TOLERANCE:
            return True
        # Left Wall (x < 1.0) and Moving Left
        elif pose.x < LOWER_LIMIT and idx < -TOLERANCE:
            return True
        # Top Wall (y > 10.0) and Moving Up
        elif pose.y > UPPER_LIMIT and idy > TOLERANCE:
            return True
        # Bottom Wall (y < 1.0) and Moving Down
        elif pose.y < LOWER_LIMIT and idy < -TOLERANCE:
            return True
            
        return False

    def check_and_trigger_avoidance(self):
        # Do not trigger if already busy
        if self.state != STATE_IDLE:
            return

        if self.pose_t1 is not None and self.pose_t2 is not None:
            # Distance Logic (just for publishing)
            pass

            # Wall Logic
            # Check Turtle 1
            if abs(self.pose_t1.linear_velocity) > 0.1 and self.check_wall_collision(self.pose_t1):
                self.trigger_avoidance(self.cmd_vel_pub_t1, "Turtle 1", self.pose_t1.linear_velocity)
                return

            # Check Turtle 2
            if abs(self.pose_t2.linear_velocity) > 0.1 and self.check_wall_collision(self.pose_t2):
                self.trigger_avoidance(self.cmd_vel_pub_t2, "Turtle 2", self.pose_t2.linear_velocity)
                return
            
            # Distance Constraint (< self.collision_threshold)
            dist = math.sqrt((self.pose_t1.x - self.pose_t2.x)**2 + (self.pose_t1.y - self.pose_t2.y)**2)
            if dist < self.collision_threshold:
                 if abs(self.pose_t1.linear_velocity) > 0.1:
                    self.trigger_avoidance(self.cmd_vel_pub_t1, "Turtle 1", self.pose_t1.linear_velocity)
                 elif abs(self.pose_t2.linear_velocity) > 0.1:
                    self.trigger_avoidance(self.cmd_vel_pub_t2, "Turtle 2", self.pose_t2.linear_velocity)

    def control_logic(self):
        # 1. Publish distance if poses are available
        if self.pose_t1 is not None and self.pose_t2 is not None:
            dist = math.sqrt((self.pose_t1.x - self.pose_t2.x)**2 + (self.pose_t1.y - self.pose_t2.y)**2)
            msg_dist = Float32()
            msg_dist.data = dist
            self.dist_publisher.publish(msg_dist)

        # 2. State Machine Logic
        current_time = self.get_clock().now().nanoseconds / 1e9
        elapsed = current_time - self.state_start_time

        if self.state == STATE_IDLE:
            pass # Waiting for trigger

        elif self.state == STATE_STOPPING:
            # Action: Publish Stop
            stop_msg = Twist()
            self.active_turtle_pub.publish(stop_msg)
            
            # Transition: After 1.0s -> TURNING
            if elapsed >= 1.0:
                self.state = STATE_TURNING
                self.state_start_time = current_time
                self.get_logger().info('Transitioning to TURNING')

        elif self.state == STATE_TURNING:
            # Action: Move Backward (at Recovery Speed)
            back_msg = Twist()
            back_msg.linear.x = -self.recovery_speed
            self.active_turtle_pub.publish(back_msg)
            
            # Transition: After 1.0s -> IDLE
            if elapsed >= 1.0:
                # Final Stop before Idle
                stop_msg = Twist()
                self.active_turtle_pub.publish(stop_msg)

                self.state = STATE_IDLE
                self.active_turtle_pub = None
                self.get_logger().info('Maneuver Complete. Back to IDLE')

def main(args=None):
    rclpy.init(args=args)
    distance_node = DistanceNode()
    try:
        rclpy.spin(distance_node)
    except KeyboardInterrupt:
        pass
    finally:
        distance_node.destroy_node()
        rclpy.shutdown()

if __name__ == '__main__':
    main()