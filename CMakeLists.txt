cmake_minimum_required(VERSION 3.20)
set(QT_CREATOR_SKIP_PACKAGE_MANAGER_SETUP ON)

project(s4)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_WITH_CLANG_TIDY "Enables clang tidy during build process" OFF)
option(TREAT_WARNINGS_AS_ERRORS "Treat warnings as erros. Better to disable for clang-tidy because of early exit" ON)
option(BUILD_TESTING "Build unit tests" ON)

if(BUILD_WITH_CLANG_TIDY)
    set(CMAKE_CXX_CLANG_TIDY "clang-tidy")
endif()

function(setup_warnings TARGET)
    if(UNIX)
        target_compile_options(${TARGET} PUBLIC -Werror -Wall -Wextra -pedantic -pedantic-errors)
        target_compile_options(${TARGET} PUBLIC -Wno-unknown-warning-option)
        target_compile_options(${TARGET} PUBLIC -Wold-style-cast)
        target_compile_options(${TARGET} PUBLIC -Wnull-dereference)

        if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
            target_compile_options(${TARGET} PUBLIC -Wduplicated-branches)
            target_compile_options(${TARGET} PUBLIC -Wduplicated-cond)
            target_compile_options(${TARGET} PUBLIC -Wsuggest-override)
            target_compile_options(${TARGET} PUBLIC -Wuseless-cast)
            target_compile_options(${TARGET} PUBLIC -Wreturn-local-addr)
        elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
            target_compile_options(${TARGET} PUBLIC -Wreturn-stack-address)
            target_compile_options(${TARGET} PUBLIC -Wloop-analysis)
        elseif("${CMAKE_CXX_COMPILER_ID}" STREQUAL "AppleClang")
            target_compile_options(${TARGET} PUBLIC -Wreturn-stack-address)
            target_compile_options(${TARGET} PUBLIC -Wloop-analysis)
        endif()
    endif()
endfunction()

# LIBS 

find_package(OpenGL REQUIRED)
find_package(imgui REQUIRED)
find_package(SDL3 REQUIRED)
find_package(asio REQUIRED)
find_package(nlohmann_json REQUIRED)

# start window
add_library(window
    src/client/ui/Window.cpp
)
target_sources(window PRIVATE
    src/client/imgui_backend/imgui_impl_sdl3.cpp
    src/client/imgui_backend/imgui_impl_opengl3.cpp
)
target_include_directories(window PRIVATE
    src/client/imgui_backend
    src/client/ui
)
target_link_libraries(window PRIVATE
    imgui::imgui
    OpenGL::GL
    PUBLIC SDL3::SDL3
)
# end window

# start ui
add_library(ui
    src/client/ui/UI_Handler.cpp
)
target_sources(ui PRIVATE
    src/client/imgui_backend/imgui_impl_sdl3.cpp
    src/client/imgui_backend/imgui_impl_opengl3.cpp
)
target_include_directories(ui PRIVATE
    src/client/imgui_backend
    src/client/ui
    src/common/
)
target_link_libraries(ui PRIVATE
    SDL3::SDL3
    PUBLIC imgui::imgui nlohmann_json::nlohmann_json
)
# end ui


# start application
add_library(application
    src/client/application/Application.cpp
)
target_include_directories(application PUBLIC
    src/client/application/
    src/common/
)
target_link_libraries(application PUBLIC asio::asio nlohmann_json::nlohmann_json)
# end application


target_link_libraries(ui PRIVATE application)
target_link_libraries(window PRIVATE ui)
target_link_libraries(window PRIVATE application)

add_executable(main_client
    src/client/main.cpp
)
setup_warnings(main_client)
target_link_libraries(main_client PRIVATE window ui application)




add_executable(main_server
    src/server/main.cpp
    src/server/Server.cpp
)
target_include_directories(main_server PUBLIC
    src/common/
    src/server/
)
target_link_libraries(main_server PRIVATE asio::asio nlohmann_json::nlohmann_json)