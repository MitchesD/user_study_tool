cmake_minimum_required(VERSION 3.21)
project(user_study_tool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(user_study_tool
    src/main.cpp
    src/Theme.cpp
    src/Theme.h
    src/ToggleSwitch.cpp
    src/ToggleSwitch.h
    src/Dataset.cpp
    src/Dataset.h
    src/Evaluation.cpp
    src/Evaluation.h
    src/ImagePanel.cpp
    src/ImagePanel.h
    src/MainWindow.cpp
    src/MainWindow.h
    src/Participant.h
    src/ParticipantDialog.cpp
    src/ParticipantDialog.h
    src/PreviewWindow.cpp
    src/PreviewWindow.h
    src/ResultsFormat.h
    src/ResultsWriter.cpp
    src/ResultsWriter.h
)

# Project headers are included relative to the repository root: #include <src/Foo.h>
target_include_directories(user_study_tool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(user_study_tool PRIVATE Qt6::Widgets)
