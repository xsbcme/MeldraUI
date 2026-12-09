add_library(MeldraUI.Engine.Implementation INTERFACE)
target_include_directories(MeldraUI.Engine.Implementation INTERFACE internal src "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/UiCore/internal")
target_link_libraries(MeldraUI.Engine.Implementation INTERFACE MeldraUI.UiProtocol MeldraUI.ImGui.Core)
add_library(MeldraUI.Engine.ImGui STATIC
    src/native/Session.cpp src/native/Ui.cpp src/native/Keys.cpp src/native/BindingCapture.cpp src/native/Grid.cpp
    src/containers/Scrollbar.cpp src/containers/Container.cpp src/containers/ScrollArea.cpp src/containers/ImGuiBridge.cpp
    src/overlays/FloatingContainer.cpp src/overlays/DialogContainer.cpp src/overlays/OverlayContainer.cpp
    src/layout/LayoutAdapter.cpp src/layout/AutoResizer.cpp)
target_link_libraries(MeldraUI.Engine.ImGui PRIVATE MeldraUI.Engine.Implementation)
meldra_target(MeldraUI.Engine.ImGui)
set_target_properties(MeldraUI.Engine.ImGui PROPERTIES FOLDER Engines)
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/GridTests.cpp")
    add_executable(MeldraUI.Grid.Tests tests/GridTests.cpp)
    target_link_libraries(MeldraUI.Grid.Tests PRIVATE MeldraUI.UiRuntime MeldraUI.Engine.Implementation)
    meldra_target(MeldraUI.Grid.Tests)
    add_test(NAME Engine.Grid COMMAND MeldraUI.Grid.Tests)
endif()
if(BUILD_TESTING)
    add_executable(MeldraUI.PlatformBinding.Tests tests/PlatformBindingTests.cpp)
    target_link_libraries(MeldraUI.PlatformBinding.Tests PRIVATE MeldraUI.UiRuntime MeldraUI.Engine.Implementation)
    meldra_target(MeldraUI.PlatformBinding.Tests)
    add_test(NAME Engine.PlatformBinding COMMAND MeldraUI.PlatformBinding.Tests)
endif()
