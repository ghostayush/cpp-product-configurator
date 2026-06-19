cmake_minimum_required(VERSION 3.16)
project(ProductConfigurator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)

add_executable(configurator
    src/main.cpp
    src/Component.cpp
    src/Configuration.cpp
    src/Constraint.cpp
    src/Database.cpp
    src/ConfiguratorEngine.cpp
)

target_include_directories(configurator PRIVATE include ${SQLite3_INCLUDE_DIRS})
target_link_libraries(configurator PRIVATE ${SQLite3_LIBRARIES})
