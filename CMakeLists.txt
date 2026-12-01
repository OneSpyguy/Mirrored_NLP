cmake_minimum_required(VERSION 3.16)
project(Mirrored_NLP CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CORE_SOURCES
    src/tokenizer/tokenizer.cpp
    src/bayes/frequency_map.cpp
    src/bayes/bayes.cpp
    src/markov/MarkovChain.cpp
    src/detector/CorpusLoader.cpp
    src/detector/Detector.cpp)

add_executable(mirrored_nlp src/main.cpp ${CORE_SOURCES})
add_executable(tests_runner tests/test_main.cpp ${CORE_SOURCES})
