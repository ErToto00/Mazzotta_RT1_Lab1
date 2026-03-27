#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "turtlesim/srv/spawn.hpp"
#include "turtlesim/srv/kill.hpp"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <map>
#include <limits>

int main(int argc, char **argv){
    
    // Initialize ROS 2 communication
    rclcpp::init(argc, argv);
    // Create a ROS 2 node named "ui_node"
    auto node = rclcpp::Node::make_shared("ui_node");

    // Dynamic map for turtle publishers
    std::map<std::string, rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr> publishers;
    
    // Pre-register publishers for the initial turtles
    publishers["turtle1"] = node->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
    publishers["turtle2"] = node->create_publisher<geometry_msgs::msg::Twist>("/turtle2/cmd_vel", 10);

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr active_publisher;
    
    // Create spawn client
    auto spawn_client = node->create_client<turtlesim::srv::Spawn>("/spawn");

    while (rclcpp::ok()){

        std::string action_choice;

        // Menu
        std::cout << "\n--- Turtle Control UI (ROS 2) ---" << std::endl;
        std::cout << "1: Move a turtle" << std::endl;
        std::cout << "2: Spawn a new turtle" << std::endl;
        std::cout << "3: Teleport a turtle" << std::endl;
        std::cout << "q: Quit" << std::endl;
        std::cout << "Choose an action: ";
        std::cin >> action_choice;

        if (action_choice == "q" || action_choice == "Q"){
            std::cout << "Exiting UI..." << std::endl;
            break;
        } else if (action_choice == "1") {
            std::string robot_choice;
            float lin_vel, ang_vel;

            std::cout << "Enter turtle name (e.g., turtle1): ";
            std::cin >> robot_choice;

            if (publishers.find(robot_choice) == publishers.end()) {
                // If we haven't seen this turtle, create a publisher for it
                publishers[robot_choice] = node->create_publisher<geometry_msgs::msg::Twist>("/" + robot_choice + "/cmd_vel", 10);
            }
            active_publisher = publishers[robot_choice];

            // Velocity commands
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

        } else if (action_choice == "2") {
            float x, y, theta;
            std::string name;
            
            std::cout << "Enter X: "; std::cin >> x;
            std::cout << "Enter Y: "; std::cin >> y;
            std::cout << "Enter Theta: "; std::cin >> theta;
            std::cout << "Enter name (e.g., turtle3): "; std::cin >> name;

            if (!spawn_client->wait_for_service(std::chrono::seconds(1))) {
                RCLCPP_ERROR(node->get_logger(), "Spawn service not available.");
                continue;
            }

            auto request = std::make_shared<turtlesim::srv::Spawn::Request>();
            request->x = x;
            request->y = y;
            request->theta = theta;
            request->name = name;

            auto result = spawn_client->async_send_request(request);
            if (rclcpp::spin_until_future_complete(node, result) == rclcpp::FutureReturnCode::SUCCESS) {
                RCLCPP_INFO(node->get_logger(), "Successfully spawned %s", result.get()->name.c_str());
                // Add publisher proactively
                publishers[name] = node->create_publisher<geometry_msgs::msg::Twist>("/" + name + "/cmd_vel", 10);
            } else {
                RCLCPP_ERROR(node->get_logger(), "Failed to call spawn service.");
            }

        } else if (action_choice == "3") {
            std::string name;
            float x, y, theta;

            std::cout << "Enter turtle name to teleport: "; std::cin >> name;
            std::cout << "Enter new X: "; std::cin >> x;
            std::cout << "Enter new Y: "; std::cin >> y;
            std::cout << "Enter new Theta: "; std::cin >> theta;

            auto kill_client = node->create_client<turtlesim::srv::Kill>("/kill");
            if (!kill_client->wait_for_service(std::chrono::seconds(1))) {
                RCLCPP_ERROR(node->get_logger(), "Kill service not available.");
                continue;
            }

            auto kill_request = std::make_shared<turtlesim::srv::Kill::Request>();
            kill_request->name = name;

            auto kill_result = kill_client->async_send_request(kill_request);
            if (rclcpp::spin_until_future_complete(node, kill_result) != rclcpp::FutureReturnCode::SUCCESS) {
                RCLCPP_ERROR(node->get_logger(), "Failed to despawn %s", name.c_str());
                continue;
            }

            if (!spawn_client->wait_for_service(std::chrono::seconds(1))) {
                RCLCPP_ERROR(node->get_logger(), "Spawn service not available.");
                continue;
            }

            auto spawn_request = std::make_shared<turtlesim::srv::Spawn::Request>();
            spawn_request->x = x;
            spawn_request->y = y;
            spawn_request->theta = theta;
            spawn_request->name = name;

            auto spawn_result = spawn_client->async_send_request(spawn_request);
            if (rclcpp::spin_until_future_complete(node, spawn_result) == rclcpp::FutureReturnCode::SUCCESS) {
                RCLCPP_INFO(node->get_logger(), "Successfully teleported (respawned) %s", name.c_str());
            } else {
                RCLCPP_ERROR(node->get_logger(), "Failed to respawn %s", name.c_str());
            }

        } else {
            std::cout << "Invalid choice. Please try again." << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }

    rclcpp::shutdown();
    return 0;
}