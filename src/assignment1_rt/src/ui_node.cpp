#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

int main(int argc, char **argv){
    
    rclcpp::init(argc, argv);
    auto node = rclcpp::Node::make_shared("ui_node");

    auto pub_turtle1 = node->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
    auto pub_turtle2 = node->create_publisher<geometry_msgs::msg::Twist>("/turtle2/cmd_vel", 10);

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr active_publisher;
    
    while (rclcpp::ok()){

        std::string robot_choice;
        float lin_vel, ang_vel;

        std::cout << "--- Turtle Control UI (ROS 2) ---" << std::endl;
        std::cout << "Select robot (turtle1 / turtle2) or press 'q' to quit: ";
        std::cin >> robot_choice;

        if (robot_choice == "1") {
            active_publisher = pub_turtle1;
        } else if (robot_choice == "2") {
            active_publisher = pub_turtle2;
        } else if (robot_choice == "q"){
            std::cout << "Exiting UI..." << std::endl;
            break;
        } else {
            std::cout << "Invalid robot name. Please try again." << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        std::cout << "Enter Linear Velocity: ";
        std::cin >> lin_vel;
        std::cout << "Enter Angular Velocity: ";
        std::cin >> ang_vel;

        geometry_msgs::msg::Twist vel_msg;
        vel_msg.linear.x = lin_vel;
        vel_msg.angular.z = ang_vel;

        active_publisher->publish(vel_msg);
        RCLCPP_INFO(node->get_logger(), "Moving %s for 1 second...", robot_choice.c_str());

        std::this_thread::sleep_for(std::chrono::seconds(1));

        vel_msg.linear.x = 0.0;
        vel_msg.angular.z = 0.0;
        active_publisher->publish(vel_msg);
        RCLCPP_INFO(node->get_logger(), "Stopped.");
    }

    rclcpp::shutdown();
    return 0;
}