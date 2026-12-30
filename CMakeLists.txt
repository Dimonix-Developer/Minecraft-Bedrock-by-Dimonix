cmake_minimum_required(VERSION 3.20)
project(MinecraftBedrockByDimonix LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "The first prototype currently targets Windows.")
endif()

add_executable(DimonixBedrockLauncher WIN32 launcher/main.cpp)
target_compile_features(DimonixBedrockLauncher PRIVATE cxx_std_17)
target_compile_definitions(DimonixBedrockLauncher PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(DimonixBedrockSplash WIN32 splash/main.cpp)
target_compile_features(DimonixBedrockSplash PRIVATE cxx_std_17)
target_compile_definitions(DimonixBedrockSplash PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(MinecraftBedrockByDimonix WIN32 src/main.cpp)
target_compile_features(MinecraftBedrockByDimonix PRIVATE cxx_std_17)
target_compile_definitions(MinecraftBedrockByDimonix PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(MinecraftBedrockByDimonix PRIVATE winhttp shell32)
