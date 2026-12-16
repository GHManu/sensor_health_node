#pragma once
//std
#include <chrono>
#include <string>
#include <unordered_map>
#include <list>
#include <iostream>

//std msg
#include "std_msgs/msg/string.hpp"

//sensor msg
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

//ros
#include "rclcpp/rclcpp.hpp"

//yaml
#include <yaml-cpp/yaml.h>
#include "sensor_health_node/Read_Config.hpp"

constexpr float TIMEOUT_THRESHOLD = 1.0f; //secondi

// stato del topic
struct TopicStatus {
  std::string name;            // nome del topic
  std::string type;            // tipo del topic
  double timeout_s;            // secondi senza messaggi prima dell'allarme
  bool warned;                 // avviso già stampato
  rclcpp::TimerBase::SharedPtr timer;  // timer di watchdog del topic, viene resettato a ogni messaggio, altrimenti stampa errore lidar/imu
  std::string topic_publisher; // topic su cui pubblicare l'alert

  TopicStatus() : name(""), type(""), timeout_s(0.0), warned(false), timer(nullptr), topic_publisher("") {}
  TopicStatus(const std::string & name, const std::string & type, double timeout, bool warned, rclcpp::TimerBase::SharedPtr timer, const std::string & tp)
      : name(name), type(type), timeout_s(timeout), warned(warned), timer(timer), topic_publisher(tp) {}
};
