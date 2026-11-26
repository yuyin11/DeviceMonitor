
cmake_minimum_required(VERSION 3.16)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(DeviceMonitor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS
  Core
  Widgets
  Network
)

add_executable(DeviceMonitor
  src/main.cpp
  src/MainWindow.h
  src/MainWindow.cpp
  src/DeviceClient.h
  src/DeviceClient.cpp
  src/TemperaturePlot.h
  src/TemperaturePlot.cpp
)

target_link_libraries(DeviceMonitor
  PRIVATE
    Qt6::Widgets
    Qt6::Network
)

add_executable(DeviceSimulator
  simulator/main.cpp
  simulator/DeviceSession.h
  simulator/DeviceSession.cpp
  simulator/SimulatedDevice.h
  simulator/SimulatedDevice.cpp
)

target_link_libraries(DeviceSimulator
  PRIVATE
    Qt6::Core
    Qt6::Network
)
