cmake_minimum_required(VERSION 3.16)

project(ChessServer LANGUAGES CXX)

find_package(Threads REQUIRED)
include(CTest)

add_executable(chess_server
	main.cpp
	ChessServer.cpp
	ClientConnection.cpp
	GameSession.cpp
	../network/Protocol.cpp
)

target_compile_features(chess_server PRIVATE cxx_std_17)

target_include_directories(chess_server PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/include"
	"${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(chess_server PRIVATE
    Threads::Threads
    ChessCore
)
set_target_properties(chess_server PROPERTIES
	CXX_EXTENSIONS OFF
)

if(MSVC)
	target_compile_options(chess_server PRIVATE /W4)
else()
	target_compile_options(chess_server PRIVATE
		-Wall
		-Wextra
		-Wpedantic
		-Wpedantic
	)
endif()

if(BUILD_TESTING)
	add_executable(chess_move_tests tests/ChessMove_test.cpp)
	target_compile_features(chess_move_tests PRIVATE cxx_std_17)
	target_include_directories(chess_move_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
	target_link_libraries(chess_move_tests PRIVATE ChessCore)
	add_test(NAME chess_move_tests COMMAND chess_move_tests)

	find_package(Python3 QUIET COMPONENTS Interpreter)
	if(Python3_Interpreter_FOUND)
		add_test(NAME game_session_tests
			COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/GameSession_test.py"
				$<TARGET_FILE:chess_server>)
		set_tests_properties(game_session_tests PROPERTIES TIMEOUT 15 RUN_SERIAL TRUE)
	endif()

	add_executable(protocol_tests
		tests/Protocol_test.cpp
		../network/Protocol.cpp
	)
	target_compile_features(protocol_tests PRIVATE cxx_std_17)
	target_include_directories(protocol_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
	add_test(NAME protocol_tests COMMAND protocol_tests)

	add_executable(client_connection_tests
		tests/ClientConnection_test.cpp
		ClientConnection.cpp
		../network/Protocol.cpp
	)
	target_compile_features(client_connection_tests PRIVATE cxx_std_17)
	target_include_directories(client_connection_tests PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/include"
		"${CMAKE_CURRENT_SOURCE_DIR}/.."
	)
	add_test(NAME client_connection_tests COMMAND client_connection_tests)
	set_tests_properties(client_connection_tests PROPERTIES TIMEOUT 15)
endif()
