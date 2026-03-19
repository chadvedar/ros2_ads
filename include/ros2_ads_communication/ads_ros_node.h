#ifndef _ADS_ROS_NODE
#define _ADS_ROS_NODE

#include "rclcpp/rclcpp.hpp"
#include "ros2_ads_communication/ads_interface.h"
#include "std_msgs/msg/int32.hpp"
#include <chrono>

using namespace std::chrono_literals;

class AdsRosNode : public rclcpp::Node, public ADS_NODE{
    public:
        AdsRosNode(AmsNetId _ams_id, char* _remote_ip, uint16_t _ams_port = AMSPORT_R0_PLC_TC3):
            Node("ads_server"),
            ADS_NODE(_ams_id,_remote_ip,_ams_port)
        {}

        bool init();

    private:
        rclcpp::Publisher<std_msgs::msg::Int32>::SharedPtr test_publisher;
        rclcpp::TimerBase::SharedPtr timer_;

        void timer_callback();
};

bool AdsRosNode::init(){
    ADS_NODE::init();
    this->test_publisher = this->create_publisher<std_msgs::msg::Int32>("test_ads_topic", 10);
    this->timer_ = this->create_wall_timer(
        500ms,
        std::bind(&AdsRosNode::timer_callback, this)
    );

    return true;
}

void AdsRosNode::timer_callback(){
    int _data = this->read_variables<int>("MAIN.nTestState");
    auto message = std_msgs::msg::Int32();
    message.data = _data;
    RCLCPP_INFO(this->get_logger(), "Publishing: %d", message.data);
    this->test_publisher->publish(message);
}

#endif