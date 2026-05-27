
find_package(Vulkan REQUIRED)

add_executable(vulkan
    main.cpp
    particle.hpp
    uniform_buffer.hpp
    renderer.hpp
    renderer.cpp
)

target_link_libraries(vulkan
    PRIVATE 
        compute_compiler_flags
        Vulkan::Vulkan
        glfw
        glm::glm
)

# --------------------------------------
# Compile Slang Shaders
# --------------------------------------
function(add_slang_shader_target TARGET)
    find_program(SLANGC_EXECUTABLE slangc REQUIRED)

    set(SHADER_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/shaders)
    file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})
    target_compile_definitions(vulkan PRIVATE SPIRV_SHADERS_DIR="${SHADER_OUTPUT_DIR}")

    set(OUTPUTS)

    foreach(ARG ${ARGN})
        string(REPLACE ":" ";" PARTS ${ARG})
        list(GET PARTS 0 INPUT_FILE)
        list(GET PARTS 1 ENTRIES_STR)

        string(REPLACE "," ";" ENTRIES ${ENTRIES_STR})

        get_filename_component(INPUT_FILE_NAME ${INPUT_FILE} NAME_WE)

        foreach(ENTRY ${ENTRIES})
            set(OUTPUT_FILE ${SHADER_OUTPUT_DIR}/${INPUT_FILE_NAME}_${ENTRY}.spv)
            get_filename_component(OUTPUT_FILE_NAME ${OUTPUT_FILE} NAME_WE)

            add_custom_command(
                OUTPUT ${OUTPUT_FILE}
                COMMAND ${SLANGC_EXECUTABLE}
                    ${INPUT_FILE}
                    -target spirv
                    -profile spirv_1_4
                    -entry ${ENTRY}
                    -o ${OUTPUT_FILE}
                DEPENDS ${INPUT_FILE}
                COMMENT "Compiling ${INPUT_FILE_NAME}.slang (${ENTRY}) -> ${OUTPUT_FILE_NAME}.spv"
                VERBATIM
            )

            list(APPEND OUTPUTS ${OUTPUT_FILE})
        endforeach()
    endforeach()

    add_custom_target(${TARGET} ALL DEPENDS ${OUTPUTS})
endfunction()

add_slang_shader_target(shaders
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/render.slang:vertMain,fragMain
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders/particle.slang:compMain
)
add_dependencies(vulkan shaders)

