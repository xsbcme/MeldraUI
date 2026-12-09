# Per-product build identity. Only the generated implementation header is private to the target.
function(meldra_product_version target)
    set(product_root "${CMAKE_CURRENT_SOURCE_DIR}")
    cmake_path(GET product_root PARENT_PATH products_root)
    cmake_path(GET products_root PARENT_PATH workspace_root)
    set(manifest "${product_root}/product.json")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${manifest}")
    file(READ "${manifest}" metadata)
    string(JSON version GET "${metadata}" version)
    set(roots "${product_root}/include" "${product_root}/src" "${product_root}/examples"
        "${product_root}/assets")
    foreach(section IN ITEMS shared dependencies integrationModules demoModules)
        string(JSON count ERROR_VARIABLE missing LENGTH "${metadata}" "${section}")
        if(NOT missing AND count GREATER 0)
            math(EXPR last "${count} - 1")
            foreach(index RANGE 0 ${last})
                string(JSON relative GET "${metadata}" "${section}" ${index})
                list(APPEND roots "${workspace_root}/${relative}")
            endforeach()
        endif()
    endforeach()
    set(inputs "${manifest}" "${product_root}/CMakeLists.txt" "${workspace_root}/CMakeLists.txt"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/ProductVersion.cmake"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/UpdateBuildVersion.cmake"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Dependencies.cmake")
    foreach(root IN LISTS roots)
        file(GLOB_RECURSE sources RELATIVE "${root}" CONFIGURE_DEPENDS
            "${root}/*.h" "${root}/*.hpp" "${root}/*.cpp" "${root}/*.c"
            "${root}/*.cmake" "${root}/CMakeLists.txt" "${root}/*.otf" "${root}/*.ttf"
            "${root}/*.png" "${root}/*.svg" "${root}/*.ico")
        # Build identity describes shipped code, not private tests or generated outputs.
        list(FILTER sources EXCLUDE REGEX "(^|/)(tests|build|out|generated)/")
        foreach(source IN LISTS sources)
            list(APPEND inputs "${root}/${source}")
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES inputs)
    list(SORT inputs)
    set(directory "${CMAKE_CURRENT_BINARY_DIR}/version")
    file(MAKE_DIRECTORY "${directory}")
    list(JOIN inputs "\n" input_text)
    file(CONFIGURE OUTPUT "${directory}/inputs.txt" CONTENT "${input_text}\n" @ONLY)
    add_custom_target(${target}.Version
        COMMAND "${CMAKE_COMMAND}" "-DINPUTS=${directory}/inputs.txt"
            "-DSTATE=${directory}/state.txt" "-DOUTPUT=${directory}/Version.generated.h"
            "-DVERSION=${version}" -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/UpdateBuildVersion.cmake"
        BYPRODUCTS "${directory}/Version.generated.h"
        COMMENT "Checking ${target} build identity" VERBATIM)
    add_dependencies(${target} ${target}.Version)
    target_include_directories(${target} PRIVATE "${directory}")
    set_target_properties(${target}.Version PROPERTIES FOLDER Products)
endfunction()
