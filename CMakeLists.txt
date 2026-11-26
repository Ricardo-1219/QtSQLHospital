cmake_minimum_required(VERSION 3.21)

project(QtSQLHospital VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Widgets Sql)
qt_standard_project_setup()

qt_add_executable(QtSQLHospital
    src/main.cpp
    src/databasemanager.cpp
    src/databasemanager.h
    src/loginpage.cpp
    src/loginpage.h
    src/homepage.cpp
    src/homepage.h
    src/patientdialog.cpp
    src/patientdialog.h
    src/patientmodel.cpp
    src/patientmodel.h
    src/patientpage.cpp
    src/patientpage.h
    src/entitypage.cpp
    src/entitypage.h
    src/mainwindow.cpp
    src/mainwindow.h
    assets/resources.qrc
)

target_link_libraries(QtSQLHospital PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)

if(WIN32)
    set_target_properties(QtSQLHospital PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

install(TARGETS QtSQLHospital
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

