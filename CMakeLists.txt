cmake_minimum_required(VERSION 3.20)
project(pag_practica1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#cosas de glfw
find_package(glfw3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

# cosas de glad
file(GLOB MY_FILES *.cpp)
file(GLOB GLAD_FILES GLAD/src/*.c)
file(GLOB IMGUI_FILES imgui/src/*.cpp)

add_executable(${PROJECT_NAME} ${MY_FILES} ${GLAD_FILES} ${IMGUI_FILES})

target_include_directories(${PROJECT_NAME} PUBLIC GLAD/include imgui/include)

target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL glm::glm)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL assimp::assimp)

#añadimos las rutas relativas de los shaders
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/shaders
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders)

        
#rutas relativas de los modelos
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/models
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/models)

#rutas relativas de los modelos
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/textures
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/textures)

