cmake_minimum_required(VERSION 3.14)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

project(petty_plusik CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CheckIncludeFileCXX)

check_include_file_cxx(any HAS_ANY)
check_include_file_cxx(string_view HAS_STRING_VIEW)
check_include_file_cxx(coroutine HAS_COROUTINE)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON) 
set(CMAKE_CXX_EXTENSIONS OFF)


find_package(Drogon CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(PostgreSQL REQUIRED)  # <-- ДОБАВИТЬ ЭТУ СТРОКУ


pkg_check_modules(SODIUM REQUIRED libsodium)

include(FetchContent)
FetchContent_Declare(
    jwt-cpp
    GIT_REPOSITORY https://github.com/Thalhammer/jwt-cpp.git
    GIT_TAG        v0.7.0  
)
FetchContent_MakeAvailable(jwt-cpp)


add_executable(${PROJECT_NAME} src/main.cc)

# CONFIGURE_DEPENDS заставляет CMake проверять появление новых файлов при каждой сборке
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "src/concurrency/*.cc" "src/concurrency/*.cpp"
    "src/controllers/*.cc" "src/controllers/*.cpp"
    "src/dto/*.cc" "src/dto/*.cpp"
    "src/filters/*.cc" "src/filters/*.cpp"
    "src/models/*.cc" "src/models/*.cpp"
    "src/plugins/*.cc" "src/plugins/*.cpp"
    "src/repositories/*.cc" "src/repositories/*.cpp"
    "src/services/*.cc" "src/services/*.cpp"
    "src/utils/*.cc" "src/utils/*.cpp"
)

drogon_create_views(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/views
                    ${CMAKE_CURRENT_BINARY_DIR})

target_include_directories(${PROJECT_NAME}
                           PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
                                   ${SODIUM_INCLUDE_DIRS})

target_sources(${PROJECT_NAME} PRIVATE ${APP_SOURCES})

target_link_libraries(${PROJECT_NAME} PRIVATE 
    Drogon::Drogon
    jwt-cpp::jwt-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
    PostgreSQL::PostgreSQL
    ${SODIUM_LIBRARIES} 
)

# add_subdirectory(test)