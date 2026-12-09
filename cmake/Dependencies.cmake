# A customer can supply its own compatible core target before add_subdirectory().
set(MELDRA_UI_IMGUI_TARGET "" CACHE STRING "Existing compatible Dear ImGui target")
if(MELDRA_UI_IMGUI_TARGET)
    if(NOT TARGET "${MELDRA_UI_IMGUI_TARGET}")
        message(FATAL_ERROR "MELDRA_UI_IMGUI_TARGET must name an existing target")
    endif()
    if(NOT MELDRA_UI_IMGUI_TARGET STREQUAL "MeldraUI.ImGui.Core")
        get_target_property(imgui_actual_target "${MELDRA_UI_IMGUI_TARGET}" ALIASED_TARGET)
        if(NOT imgui_actual_target)
            set(imgui_actual_target "${MELDRA_UI_IMGUI_TARGET}")
        endif()
        add_library(MeldraUI.ImGui.Core ALIAS "${imgui_actual_target}")
    endif()
else()
    if(NOT MELDRA_UI_IMGUI_SOURCE_DIR)
        set(MELDRA_UI_IMGUI_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../third_party/imgui" CACHE PATH "Pinned ImGui source" FORCE)
    endif()
    add_library(MeldraUI.ImGui.Core STATIC
        "${MELDRA_UI_IMGUI_SOURCE_DIR}/imgui.cpp"
        "${MELDRA_UI_IMGUI_SOURCE_DIR}/imgui_draw.cpp"
        "${MELDRA_UI_IMGUI_SOURCE_DIR}/imgui_tables.cpp"
        "${MELDRA_UI_IMGUI_SOURCE_DIR}/imgui_widgets.cpp")
    target_include_directories(MeldraUI.ImGui.Core SYSTEM PUBLIC "${MELDRA_UI_IMGUI_SOURCE_DIR}")
    set_target_properties(MeldraUI.ImGui.Core PROPERTIES FOLDER Dependencies)
endif()
function(meldra_target target)
    target_compile_features(${target} PUBLIC cxx_std_20)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive- /utf-8 /Zc:__cplusplus>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>)
endfunction()

# Only the engine/submission implementation inherits this private native ABI.
get_target_property(meldra_native_target MeldraUI.ImGui.Core ALIASED_TARGET)
if(NOT meldra_native_target)
    set(meldra_native_target MeldraUI.ImGui.Core)
endif()
get_target_property(meldra_native_imported ${meldra_native_target} IMPORTED)
if(meldra_native_imported)
    message(FATAL_ERROR "Prebuilt ImGui targets cannot be configured for the private engine ABI. Supply a source target or use the bundled core.")
endif()
target_compile_definitions(${meldra_native_target} PUBLIC IMGUI_USER_CONFIG="native/Config.h")
target_include_directories(${meldra_native_target} SYSTEM PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}/../engines/ImGui/src" "${CMAKE_CURRENT_LIST_DIR}/../shared/UiCore/include")
target_compile_features(${meldra_native_target} PUBLIC cxx_std_20)
