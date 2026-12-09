# Shared by all demo backends and the page-layout regression; never a product dependency.
add_library(VioletUI.Demo.Content STATIC
    DemoMenu.cpp DemoCards.cpp
    pages/basic/Actions.cpp
    pages/basic/Display.cpp
    pages/composition/Workspace.cpp
    pages/data/TableControls.cpp
    pages/feedback/Status.cpp
    pages/form/ColorControls.cpp
    pages/form/Forms.cpp
    pages/form/Inputs.cpp
    pages/form/Selection.cpp
    pages/foundation/StyleControls.cpp
    pages/layout/ContainerControls.cpp
    pages/layout/LayoutExamples.cpp
    pages/navigation/Navigation.cpp
    pages/navigation/PaginationControls.cpp
    pages/overlays/OverlayControls.cpp
    pages/overlays/PopoverControls.cpp)
target_link_libraries(VioletUI.Demo.Content PUBLIC VioletUI)
meldra_target(VioletUI.Demo.Content)

set(backends Dx9 Dx11 Dx12)
if(MELDRA_UI_DEMO_VULKAN)
    list(APPEND backends Vulkan)
endif()
foreach(backend IN LISTS backends)
    set(target VioletUI.Demo.${backend})
    add_executable(${target} Main.cpp)
    target_link_libraries(${target} PRIVATE VioletUI.Demo.Content MeldraUI.Demo.Host MeldraUI.Demo.${backend})
    target_compile_definitions(${target} PRIVATE VIOLET_DEMO_BACKEND="${backend}")
    meldra_target(${target})
    if(MSVC)
        # Standard argv and captured test logs without opening a console per demo.
        target_link_options(${target} PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/../../assets/NotoSansSC-Regular.otf"
            "${CMAKE_CURRENT_SOURCE_DIR}/../../assets/OFL.txt" "$<TARGET_FILE_DIR:${target}>/assets")
    if(BUILD_TESTING)
        add_test(NAME ${target}.Smoke COMMAND ${target} --smoke-test)
        set_tests_properties(${target}.Smoke PROPERTIES TIMEOUT 60)
        if(backend STREQUAL "Dx11" OR backend STREQUAL "Dx12")
            add_test(NAME ${target}.Warp COMMAND ${target} --smoke-test --warp)
            set_tests_properties(${target}.Warp PROPERTIES TIMEOUT 60)
        endif()
    endif()
endforeach()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../tests/DemoLayoutTests.cpp")
    add_executable(VioletUI.DemoLayout.Tests ../../tests/DemoLayoutTests.cpp)
    target_link_libraries(VioletUI.DemoLayout.Tests PRIVATE VioletUI.Demo.Content MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.DemoLayout.Tests)
    add_test(NAME VioletUI.DemoLayout COMMAND VioletUI.DemoLayout.Tests)
endif()
