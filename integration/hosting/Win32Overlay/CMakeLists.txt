if(NOT WIN32)
    message(FATAL_ERROR "Win32 overlay hosting targets Windows")
endif()
if(NOT TARGET MeldraUI.Platform.Win32)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../platforms/Win32"
        "${CMAKE_CURRENT_BINARY_DIR}/platform-Win32")
endif()
if(NOT TARGET MeldraUI.Renderer.Dx11)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../renderers" "${CMAKE_CURRENT_BINARY_DIR}/renderers")
endif()
set(overlaySources src/Win32Overlay.cpp src/CompositionSurface.cpp src/InteractiveRegions.cpp src/NativeDisplayAffinity.cpp src/TargetState.cpp)
add_library(MeldraUI.Hosting.Win32Overlay STATIC ${overlaySources}
    src/backends/D3D11/D3D11OverlayBackend.cpp)
add_library(MeldraUI::Hosting::Win32Overlay ALIAS MeldraUI.Hosting.Win32Overlay)
target_include_directories(MeldraUI.Hosting.Win32Overlay PUBLIC include PRIVATE src)
target_link_libraries(MeldraUI.Hosting.Win32Overlay
    PUBLIC MeldraUI.UiRuntime
    PRIVATE MeldraUI.Platform.Win32 MeldraUI.Renderer.Dx11 d3d11 dxgi dcomp dwmapi ole32 user32)
target_compile_definitions(MeldraUI.Hosting.Win32Overlay PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
meldra_target(MeldraUI.Hosting.Win32Overlay)

add_library(MeldraUI.Hosting.Win32Overlay.D3D12 STATIC ${overlaySources}
    src/backends/D3D12/D3D12OverlayBackend.cpp)
add_library(MeldraUI::Hosting::Win32Overlay.D3D12 ALIAS MeldraUI.Hosting.Win32Overlay.D3D12)
target_include_directories(MeldraUI.Hosting.Win32Overlay.D3D12 PUBLIC include PRIVATE src)
target_link_libraries(MeldraUI.Hosting.Win32Overlay.D3D12
    PUBLIC MeldraUI.UiRuntime
    PRIVATE MeldraUI.Platform.Win32 MeldraUI.Renderer.Dx12 d3d12 dxgi dcomp dwmapi ole32 user32)
target_compile_definitions(MeldraUI.Hosting.Win32Overlay.D3D12 PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
meldra_target(MeldraUI.Hosting.Win32Overlay.D3D12)

if(BUILD_TESTING)
    add_executable(MeldraUI.Hosting.Win32Overlay.TargetState.Tests tests/TargetStateTests.cpp src/TargetState.cpp)
    target_include_directories(MeldraUI.Hosting.Win32Overlay.TargetState.Tests PRIVATE src include)
    target_link_libraries(MeldraUI.Hosting.Win32Overlay.TargetState.Tests PRIVATE MeldraUI.UiRuntime user32 dwmapi)
    target_compile_definitions(MeldraUI.Hosting.Win32Overlay.TargetState.Tests
        PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    meldra_target(MeldraUI.Hosting.Win32Overlay.TargetState.Tests)
    add_test(NAME Hosting.Win32Overlay.TargetState COMMAND MeldraUI.Hosting.Win32Overlay.TargetState.Tests)
    set_tests_properties(Hosting.Win32Overlay.TargetState PROPERTIES TIMEOUT 30)
    add_executable(MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests
        tests/ResourcesAndRegionsTests.cpp src/InteractiveRegions.cpp)
    target_include_directories(MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests PRIVATE src include)
    target_link_libraries(MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests
        PRIVATE MeldraUI.UiRuntime user32 gdi32)
    target_compile_definitions(MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests
        PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    meldra_target(MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests)
    add_test(NAME Hosting.Win32Overlay.ResourcesAndRegions
        COMMAND MeldraUI.Hosting.Win32Overlay.ResourcesAndRegions.Tests)
    add_executable(MeldraUI.Hosting.Win32Overlay.Tests tests/OverlayTests.cpp)
    target_link_libraries(MeldraUI.Hosting.Win32Overlay.Tests PRIVATE MeldraUI.Hosting.Win32Overlay)
    target_compile_definitions(MeldraUI.Hosting.Win32Overlay.Tests PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    meldra_target(MeldraUI.Hosting.Win32Overlay.Tests)
    add_test(NAME Hosting.Win32Overlay COMMAND MeldraUI.Hosting.Win32Overlay.Tests)
    set_tests_properties(Hosting.Win32Overlay PROPERTIES TIMEOUT 30)
    if(TARGET VioletUI)
        add_executable(MeldraUI.Hosting.Win32Overlay.VioletE2E tests/OverlayVioletE2E.cpp)
        target_link_libraries(MeldraUI.Hosting.Win32Overlay.VioletE2E
            PRIVATE MeldraUI.Hosting.Win32Overlay VioletUI)
        target_compile_definitions(MeldraUI.Hosting.Win32Overlay.VioletE2E
            PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
        meldra_target(MeldraUI.Hosting.Win32Overlay.VioletE2E)
        add_test(NAME Hosting.Win32Overlay.VioletE2E COMMAND MeldraUI.Hosting.Win32Overlay.VioletE2E)
        set_tests_properties(Hosting.Win32Overlay.VioletE2E PROPERTIES TIMEOUT 30)
    endif()
    add_executable(MeldraUI.Hosting.Win32Overlay.D3D12.Tests tests/OverlayTests.cpp)
    target_link_libraries(MeldraUI.Hosting.Win32Overlay.D3D12.Tests PRIVATE MeldraUI.Hosting.Win32Overlay.D3D12)
    target_compile_definitions(MeldraUI.Hosting.Win32Overlay.D3D12.Tests
        PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    meldra_target(MeldraUI.Hosting.Win32Overlay.D3D12.Tests)
    add_test(NAME Hosting.Win32Overlay.D3D12 COMMAND MeldraUI.Hosting.Win32Overlay.D3D12.Tests)
    set_tests_properties(Hosting.Win32Overlay.D3D12 PROPERTIES TIMEOUT 30)
    if(TARGET VioletUI)
        add_executable(MeldraUI.Hosting.Win32Overlay.D3D12.VioletE2E tests/OverlayVioletE2E.cpp)
        target_link_libraries(MeldraUI.Hosting.Win32Overlay.D3D12.VioletE2E
            PRIVATE MeldraUI.Hosting.Win32Overlay.D3D12 VioletUI)
        target_compile_definitions(MeldraUI.Hosting.Win32Overlay.D3D12.VioletE2E
            PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
        meldra_target(MeldraUI.Hosting.Win32Overlay.D3D12.VioletE2E)
        add_test(NAME Hosting.Win32Overlay.D3D12.VioletE2E
            COMMAND MeldraUI.Hosting.Win32Overlay.D3D12.VioletE2E)
        set_tests_properties(Hosting.Win32Overlay.D3D12.VioletE2E PROPERTIES TIMEOUT 30)
    endif()
endif()
