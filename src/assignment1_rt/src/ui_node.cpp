#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

int main(int argc, char **argv){
    
    // Initialize ROS 2 communication
    rclcpp::init(argc, argv);
    // Create a ROS 2 node named "ui_node"
    auto node = rclcpp::Node::make_shared("ui_node");

    // Create publishers to send velocity commands to turtle1 and turtle2
    auto pub_turtle1 = node->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
    auto pub_turtle2 = node->create_publisher<geometry_msgs::msg::Twist>("/turtle2/cmd_vel", 10);

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr active_publisher;
    
    while (rclcpp::ok()){

        std::string robot_choice;
        float lin_vel, ang_vel;

        // Menu
        std::cout << "--- Turtle Control UI (ROS 2) ---" << std::endl;
        std::cout << "Select turtle robot (1/2) or press 'q' to quit: ";
        std::cin >> robot_choice;

        // Turtle selection
        if (robot_choice == "1") {
            active_publisher = pub_turtle1;
        } else if (robot_choice == "2") {
            active_publisher = pub_turtle2;
        } else if (robot_choice == "q" || robot_choice == "Q"){
            std::cout << "Exiting UI..." << std::endl;
            break;
        } else {
            // Handle invalid input
            std::cout << "Invalid robot name. Please try again." << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        // Velocity commands
        std::cout << "Enter Linear Velocity: ";
        std::cin >> lin_vel;
        std::cout << "Enter Angular Velocity: ";
        std::cin >> ang_vel;

        // Velocity
        geometry_msgs::msg::Twist vel_msg;
        vel_msg.linear.x = lin_vel;
        vel_msg.angular.z = ang_vel;

        // Publish the command to move the turtle
        active_publisher->publish(vel_msg);
        RCLCPP_INFO(node->get_logger(), "Moving %s for 1 second...", robot_choice.c_str());

        // Wait for 1 second
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // Stop the turtle after the time window
        vel_msg.linear.x = 0.0;
        vel_msg.angular.z = 0.0;
        active_publisher->publish(vel_msg);
        RCLCPP_INFO(node->get_logger(), "Stopped.");
    }

    rclcpp::shutdown();
    return 0;
}