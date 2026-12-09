cmake_minimum_required(VERSION 3.24)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/product.json" violet_manifest)
string(JSON violet_version GET "${violet_manifest}" version)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(VioletUI VERSION ${violet_version} LANGUAGES CXX)
    set(MELDRA_UI_BUILD_DEMOS OFF CACHE BOOL "Internal demos")
    include(../../cmake/Dependencies.cmake)
    add_subdirectory(../../shared/Layout "${CMAKE_CURRENT_BINARY_DIR}/shared/Layout")
    add_subdirectory(../../shared/UiCore "${CMAKE_CURRENT_BINARY_DIR}/shared/UiCore")
    add_subdirectory(../../shared/UiRuntime "${CMAKE_CURRENT_BINARY_DIR}/shared/UiRuntime")
endif()

add_library(VioletUI STATIC
    src/Version.cpp src/components/MenuBrand.cpp src/components/MenuFooter.cpp
    src/widgets/Icon.cpp src/widgets/IconButton.cpp src/widgets/Spinner.cpp src/widgets/Textarea.cpp
    src/widgets/detail/IconDrawing.cpp src/components/detail/OptionRow.cpp
    src/components/Select.cpp src/components/Dropdown.cpp src/components/NavigationMenu.cpp
    src/components/Loading.cpp src/components/Empty.cpp src/components/Alert.cpp src/style/Style.cpp src/style/Theme.cpp src/state/Context.cpp
    src/widgets/detail/Interaction.cpp src/widgets/detail/Caption.cpp src/widgets/Button.cpp src/widgets/Switch.cpp
    src/widgets/Input.cpp src/widgets/InputNumber.cpp src/widgets/Keybind.cpp
    src/widgets/Slider.cpp src/widgets/ColorPicker.cpp src/widgets/ColorSwatch.cpp src/components/ColorField.cpp
    src/widgets/Text.cpp src/widgets/Avatar.cpp src/widgets/Divider.cpp src/containers/Menu.cpp src/containers/Card.cpp
    src/containers/Scrollbar.cpp
    src/widgets/Checkbox.cpp src/widgets/Radio.cpp src/widgets/Segmented.cpp
    src/widgets/Progress.cpp src/widgets/Tooltip.cpp src/widgets/Tag.cpp src/components/Badge.cpp
    src/components/CheckboxGroup.cpp src/components/RadioGroup.cpp src/components/Tabs.cpp src/components/Collapse.cpp
    src/components/Form.cpp src/components/FormItem.cpp src/components/Popover.cpp src/components/MenuNavigation.cpp
    src/components/Message.cpp src/components/detail/MessageIcon.cpp src/components/Dialog.cpp src/components/DialogActions.cpp
    src/components/ConfirmDialog.cpp src/widgets/CloseButton.cpp
    src/components/Pagination.cpp src/components/detail/PaginationModel.cpp src/components/detail/PaginationView.cpp
    src/components/Table.cpp src/components/detail/TableModel.cpp
    src/layout/LayoutAdapter.cpp)
add_library(VioletUI::VioletUI ALIAS VioletUI)
target_include_directories(VioletUI PUBLIC include PRIVATE src)
target_link_libraries(VioletUI PUBLIC MeldraUI.UiRuntime PRIVATE MeldraUI.UiProtocol)
meldra_target(VioletUI)
include(../../cmake/ProductVersion.cmake)
meldra_product_version(VioletUI)
set_target_properties(VioletUI PROPERTIES VERSION ${violet_version} FOLDER Products)

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/TableTests.cpp")
    add_executable(VioletUI.Table.Tests tests/TableTests.cpp)
    target_link_libraries(VioletUI.Table.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.Table.Tests PRIVATE src)
    meldra_target(VioletUI.Table.Tests)
    add_test(NAME VioletUI.Table COMMAND VioletUI.Table.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/TabsTests.cpp")
    add_executable(VioletUI.Tabs.Tests tests/TabsTests.cpp)
    target_link_libraries(VioletUI.Tabs.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.Tabs.Tests)
    add_test(NAME VioletUI.Tabs COMMAND VioletUI.Tabs.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ColorControlsTests.cpp")
    add_executable(VioletUI.ColorControls.Tests tests/ColorControlsTests.cpp)
    target_link_libraries(VioletUI.ColorControls.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.ColorControls.Tests PRIVATE src)
    meldra_target(VioletUI.ColorControls.Tests)
    add_test(NAME VioletUI.ColorControls COMMAND VioletUI.ColorControls.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/KeybindTests.cpp")
    add_executable(VioletUI.Keybind.Tests tests/KeybindTests.cpp)
    target_link_libraries(VioletUI.Keybind.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.Keybind.Tests)
    add_test(NAME VioletUI.Keybind COMMAND VioletUI.Keybind.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/LibraryCompletionTests.cpp")
    add_executable(VioletUI.LibraryCompletion.Tests tests/LibraryCompletionTests.cpp)
    target_link_libraries(VioletUI.LibraryCompletion.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.LibraryCompletion.Tests)
    add_test(NAME VioletUI.LibraryCompletion COMMAND VioletUI.LibraryCompletion.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ComponentGeometryTests.cpp")
    add_executable(VioletUI.ComponentGeometry.Tests tests/ComponentGeometryTests.cpp)
    target_link_libraries(VioletUI.ComponentGeometry.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.ComponentGeometry.Tests)
    add_test(NAME VioletUI.ComponentGeometry COMMAND VioletUI.ComponentGeometry.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/MenuShellTests.cpp")
    add_executable(VioletUI.MenuShell.Tests tests/MenuShellTests.cpp)
    target_link_libraries(VioletUI.MenuShell.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.MenuShell.Tests)
    add_test(NAME VioletUI.MenuShell COMMAND VioletUI.MenuShell.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/PaginationTests.cpp")
    add_executable(VioletUI.Pagination.Tests tests/PaginationTests.cpp)
    target_link_libraries(VioletUI.Pagination.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.Pagination.Tests PRIVATE src)
    meldra_target(VioletUI.Pagination.Tests)
    add_test(NAME VioletUI.Pagination COMMAND VioletUI.Pagination.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/OverlayTests.cpp")
    add_executable(VioletUI.Overlay.Tests tests/OverlayTests.cpp)
    target_link_libraries(VioletUI.Overlay.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.Overlay.Tests PRIVATE src)
    meldra_target(VioletUI.Overlay.Tests)
    add_test(NAME VioletUI.Overlays COMMAND VioletUI.Overlay.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ThemeTests.cpp")
    add_executable(VioletUI.Theme.Tests tests/ThemeTests.cpp)
    target_link_libraries(VioletUI.Theme.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.Theme.Tests PRIVATE src)
    meldra_target(VioletUI.Theme.Tests)
    add_test(NAME VioletUI.Theme COMMAND VioletUI.Theme.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ContainerComponentsTests.cpp")
    add_executable(VioletUI.ContainerComponents.Tests tests/ContainerComponentsTests.cpp)
    target_link_libraries(VioletUI.ContainerComponents.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.ContainerComponents.Tests)
    add_test(NAME VioletUI.ContainerComponents COMMAND VioletUI.ContainerComponents.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/InteractionTests.cpp")
    add_executable(VioletUI.Interaction.Tests tests/InteractionTests.cpp)
    target_link_libraries(VioletUI.Interaction.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.Interaction.Tests)
    add_test(NAME VioletUI.Interactions COMMAND VioletUI.Interaction.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ControlsTests.cpp")
    add_executable(VioletUI.Controls.Tests tests/ControlsTests.cpp)
    target_link_libraries(VioletUI.Controls.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.Controls.Tests)
    add_test(NAME VioletUI.Controls COMMAND VioletUI.Controls.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/ExtendedControlsTests.cpp")
    add_executable(VioletUI.ExtendedControls.Tests tests/ExtendedControlsTests.cpp)
    target_link_libraries(VioletUI.ExtendedControls.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.ExtendedControls.Tests)
    add_test(NAME VioletUI.ExtendedControls COMMAND VioletUI.ExtendedControls.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/PopoverTests.cpp")
    add_executable(VioletUI.Popover.Tests tests/PopoverTests.cpp)
    target_link_libraries(VioletUI.Popover.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    target_include_directories(VioletUI.Popover.Tests PRIVATE src)
    meldra_target(VioletUI.Popover.Tests)
    add_test(NAME VioletUI.Popover COMMAND VioletUI.Popover.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/DisplayControlsTests.cpp")
    add_executable(VioletUI.DisplayControls.Tests tests/DisplayControlsTests.cpp)
    target_link_libraries(VioletUI.DisplayControls.Tests PRIVATE VioletUI MeldraUI.Engine.Implementation)
    meldra_target(VioletUI.DisplayControls.Tests)
    add_test(NAME VioletUI.DisplayControls COMMAND VioletUI.DisplayControls.Tests)
endif()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/PublicClientTests.cpp")
    add_executable(VioletUI.PublicClient.Tests tests/PublicClientTests.cpp)
    target_link_libraries(VioletUI.PublicClient.Tests PRIVATE VioletUI::VioletUI)
    meldra_target(VioletUI.PublicClient.Tests)
    add_test(NAME VioletUI.PublicClient COMMAND VioletUI.PublicClient.Tests)
    set_tests_properties(VioletUI.PublicClient PROPERTIES TIMEOUT 30)
endif()

option(MELDRA_UI_BUILD_SAMPLES "Build customer API samples without a graphics device" OFF)
if(MELDRA_UI_BUILD_SAMPLES)
    add_executable(VioletUI.Sample samples/Frame.cpp)
    target_link_libraries(VioletUI.Sample PRIVATE VioletUI::VioletUI)
    meldra_target(VioletUI.Sample)
    add_executable(VioletUI.Recipes samples/Recipes.cpp)
    target_link_libraries(VioletUI.Recipes PRIVATE VioletUI::VioletUI)
    meldra_target(VioletUI.Recipes)
    if(BUILD_TESTING)
        add_test(NAME VioletUI.Recipes COMMAND VioletUI.Recipes)
    endif()
endif()
