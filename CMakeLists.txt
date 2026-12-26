# Linux build of the HM3 game (Main15.cpp). Windows still uses GLUTENGINE.sln.
cmake_minimum_required(VERSION 3.16)
project(HM3 C CXX)
set(CMAKE_CXX_STANDARD 14)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)
find_package(SDL2) # optional: controller support

set(G ${CMAKE_SOURCE_DIR}/GLUTENGINE)
add_executable(hm3 ${G}/Main15.cpp ${G}/Mesh.cpp ${G}/Texture.cpp ${G}/shader.cpp
  ${G}/obj_loader.cpp ${G}/stb_image.c linux/startup.cpp)
# linux/include comes first so its GLEW and GLUT headers win; GLM is the bundled copy.
target_include_directories(hm3 BEFORE PRIVATE linux/include)
target_include_directories(hm3 SYSTEM PRIVATE LIBandINCLUDE64/include)
target_link_libraries(hm3 PRIVATE GLUT::GLUT OpenGL::GL OpenGL::GLU)

if(SDL2_FOUND)
  target_sources(hm3 PRIVATE ${G}/gamepad.cpp)
  target_compile_definitions(hm3 PRIVATE HM3_GAMEPAD)
  target_link_libraries(hm3 PRIVATE SDL2::SDL2)
else()
  message(WARNING "SDL2 not found: building without controller support")
endif()

# Run from a copy of the data, so saving never edits the tracked files.
# Real models in res/meshes replace the placeholders. An existing save is kept.
set(R $<TARGET_FILE_DIR:hm3>/res)
add_custom_target(gamedata ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${G}/res/textures ${R}/textures
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${G}/res/meshes/placeholder ${R}/meshes
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${G}/res/meshes ${R}/meshes
  COMMAND ${CMAKE_COMMAND} -E make_directory ${R}/saves
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${G}/Grid.txt $<TARGET_FILE_DIR:hm3>/Grid.txt)
