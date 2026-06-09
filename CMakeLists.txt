cmake_minimum_required(VERSION 3.12...3.31)
project(myservice CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(DownloadUserver)

set(USERVER_FEATURE_POSTGRESQL ON CACHE BOOL "Enable userver PostgreSQL support")

find_package(userver COMPONENTS core postgresql QUIET)
if(NOT userver_FOUND)
 download_userver(TRY_DIR third_party/userver)
endif()

userver_setup_environment()

add_executable(${PROJECT_NAME}
 src/main.cpp
 src/static_handlers.cpp
 src/todo_handlers.cpp
 src/todo_repository.cpp
)
target_link_libraries(${PROJECT_NAME} PRIVATE userver::core userver::postgresql)

include(GNUInstallDirs)

if(DEFINED ENV{PREFIX})
 file(TO_CMAKE_PATH "$ENV{PREFIX}" PREFIX_PATH)
 set(CMAKE_INSTALL_PREFIX "${PREFIX_PATH}")
endif()

file(GLOB CONFIGS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/configs/*.yaml ${CMAKE_CURRENT_SOURCE_DIR}/configs/*.json)

install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${PROJECT_NAME})
install(FILES ${CONFIGS_FILES} DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/${PROJECT_NAME} COMPONENT ${PROJECT_NAME})

userver_testsuite_add(
    SERVICE_TARGET ${PROJECT_NAME}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests
    PYTEST_ARGS
        --service-config=${CMAKE_CURRENT_SOURCE_DIR}/configs/static_config.yaml
        --service-binary=${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}
        --service-config-vars=${CMAKE_CURRENT_SOURCE_DIR}/configs/config_vars.testing.yaml
)