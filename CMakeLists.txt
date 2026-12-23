cmake_minimum_required(VERSION 3.16)
project(SimpleQtElevator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(SimpleQtElevator
    main.cpp
    SimpleQtElevator.h
    ElevatorLogic.h
    ElevatorStyles.h
)

target_link_libraries(SimpleQtElevator PRIVATE Qt6::Widgets)
