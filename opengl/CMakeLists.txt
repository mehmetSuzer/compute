
find_package(OpenGL REQUIRED)

add_executable(opengl
    main.cpp
    glad/glad.c
    glad/glad.h
    glad/khrplatform.h
    error.hpp
    error.cpp
    vertex.hpp
    vertex.cpp
    mesh.hpp
    mesh.cpp
    texture.hpp
    texture.cpp
    shader_program.hpp
    shader_program.cpp
)

target_link_libraries(opengl
    PRIVATE 
        compute_compiler_flags
        OpenGL::GL
        glfw
        glm::glm
)

# --------------------------------------
# Copy GLSL Shaders
# --------------------------------------
set(GLSL_INPUT_DIR  ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(GLSL_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
if(EXISTS ${GLSL_INPUT_DIR})
    file(GLOB_RECURSE GLSL_FILES RELATIVE "${GLSL_INPUT_DIR}" "${GLSL_INPUT_DIR}/*")
    set(GLSL_OUTPUTS)

    foreach(FILE ${GLSL_FILES})
        set(SRC "${GLSL_INPUT_DIR}/${FILE}")
        set(DST "${GLSL_OUTPUT_DIR}/${FILE}")
        get_filename_component(DST_DIR "${DST}" DIRECTORY)
        
        file(MAKE_DIRECTORY "${DST_DIR}")

        add_custom_command(
            OUTPUT "${DST}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SRC}" "${DST}"
            DEPENDS "${SRC}"
            COMMENT "Copying GLSL shader: ${FILE}"
            VERBATIM
        )

        list(APPEND GLSL_OUTPUTS "${DST}")
    endforeach()

    add_custom_target(copy_glsl ALL DEPENDS ${GLSL_OUTPUTS})
    target_compile_definitions(opengl PRIVATE GLSL_SHADERS_DIR="${GLSL_OUTPUT_DIR}")
    add_dependencies(opengl copy_glsl)
endif()