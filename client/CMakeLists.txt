cmake_minimum_required(VERSION 3.16)

project(ChessClient LANGUAGES CXX)

if(NOT TARGET ChessCore)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../chessEngine" "${CMAKE_CURRENT_BINARY_DIR}/chessEngine")
endif()

add_executable(chess_client
    main.cpp
    ../server/ClientConnection.cpp
    ../network/Protocol.cpp
)

target_compile_features(chess_client PRIVATE cxx_std_17)
target_link_libraries(chess_client PRIVATE ChessCore)

target_include_directories(chess_client PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../server/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

set_target_properties(chess_client PROPERTIES
    CXX_EXTENSIONS OFF
)

target_compile_options(chess_client PRIVATE
    -Wall
    -Wextra
    -Wpedantic
	-Werror
)

if(BUILD_TESTING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME client_state_tests
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../server/tests/ClientState_test.py"
                $<TARGET_FILE:chess_client>)
        set_tests_properties(client_state_tests PROPERTIES TIMEOUT 15)
    endif()
endif()
