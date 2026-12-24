"""Lane follower: finds the two dark lines in the camera image and steers between them."""
import cv2
import numpy as np
import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Image
from geometry_msgs.msg import Twist
from cv_bridge import CvBridge


class LaneFollower(Node):
    def __init__(self):
        super().__init__('lane_follower')
        self.declare_parameter('speed', 0.3)          # m/s forward
        self.declare_parameter('kp', 1.6)              # steering gain
        self.declare_parameter('dark_threshold', 80)   # pixels darker than this count as tape
        self.declare_parameter('roi_top', 0.25)        # use the image below this fraction of its height
        self.bridge = CvBridge()
        self.lane_width_px = None
        self.last_steer = 0.0
        self.cmd_pub = self.create_publisher(Twist, '/cmd_vel', 10)
        self.debug_pub = self.create_publisher(Image, '/lane/debug', 10)
        self.create_subscription(Image, '/camera/image', self.on_image, 10)
        self.get_logger().info('Lane follower started')

    def on_image(self, msg):
        p = lambda n: self.get_parameter(n).value
        frame = self.bridge.imgmsg_to_cv2(msg, 'bgr8')
        h, w = frame.shape[:2]
        top = int(h * p('roi_top'))
        gray = cv2.cvtColor(frame[top:], cv2.COLOR_BGR2GRAY)
        mask = (gray < p('dark_threshold')).astype(np.uint8)
        ys, xs = np.nonzero(mask)

        cmd = Twist()
        left, right = xs[xs < w / 2], xs[xs >= w / 2]
        center = None
        if len(left) > 30 and len(right) > 30:
            l, r = left.mean(), right.mean()
            self.lane_width_px = r - l
            center = (l + r) / 2
        elif len(left) > 30 and self.lane_width_px:
            center = left.mean() + self.lane_width_px / 2
        elif len(right) > 30 and self.lane_width_px:
            center = right.mean() - self.lane_width_px / 2

        if center is None:
            status = 'NO LANE - STOP'
        else:
            error = (center - w / 2) / (w / 2)       # -1 (lane is left) .. +1 (lane is right)
            steer = -p('kp') * error
            steer = 0.6 * self.last_steer + 0.4 * steer   # smooth it
            self.last_steer = steer
            cmd.linear.x = p('speed')
            cmd.angular.z = float(np.clip(steer, -1.5, 1.5))
            status = f'err {error:+.2f} steer {cmd.angular.z:+.2f}'
        self.cmd_pub.publish(cmd)

        dbg = frame.copy()
        dbg[top:][mask > 0] = (0, 0, 255)
        cv2.line(dbg, (w // 2, top), (w // 2, h), (255, 255, 0), 1)
        if center is not None:
            cv2.line(dbg, (int(center), top), (int(center), h), (0, 255, 0), 2)
        cv2.putText(dbg, status, (5, 15), cv2.FONT_HERSHEY_SIMPLEX, 0.4, (0, 0, 0), 1)
        self.debug_pub.publish(self.bridge.cv2_to_imgmsg(dbg, 'bgr8'))


def main():
    rclpy.init()
    node = LaneFollower()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    node.cmd_pub.publish(Twist())   # stop the car on exit
    node.destroy_node()
    rclpy.try_shutdown()
