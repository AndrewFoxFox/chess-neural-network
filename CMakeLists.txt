cmake_minimum_required(VERSION 3.25)
project(ChessNeuralNetwork LANGUAGES CXX)

add_library(chess
  src/piece.cpp
  src/board.cpp
  src/attacks.cpp
  src/position.cpp
  src/move_generator.cpp
  src/game.cpp)
target_include_directories(chess PUBLIC src)
target_compile_features(chess PUBLIC cxx_std_20)
if(MSVC)
  target_compile_options(chess PUBLIC /W4 /WX /permissive-)
endif()

add_executable(play src/play.cpp)
target_link_libraries(play PRIVATE chess)

enable_testing()
foreach(test board_test position_test perft_test game_test)
  add_executable(${test} tests/${test}.cpp)
  target_link_libraries(${test} PRIVATE chess)
  add_test(NAME ${test} COMMAND ${test})
endforeach()
