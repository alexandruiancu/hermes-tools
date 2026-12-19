cmake_minimum_required(VERSION 3.16)
project(ai_router)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Boost 1.70 REQUIRED CONFIG COMPONENTS system)
find_package(OpenSSL REQUIRED)

add_executable(ai_router src/main.cpp src/proxy.cpp src/metrics.cpp)

target_include_directories(ai_router PRIVATE
    ${Boost_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(ai_router PRIVATE
    Boost::system
    OpenSSL::SSL    hermes_common
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    pthread
)
