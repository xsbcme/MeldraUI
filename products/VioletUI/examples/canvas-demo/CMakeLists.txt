add_executable(VioletUI.Canvas.Dx11 Main.cpp)
target_link_libraries(VioletUI.Canvas.Dx11 PRIVATE VioletUI MeldraUI.Demo.Host MeldraUI.Demo.Dx11)
meldra_target(VioletUI.Canvas.Dx11)
if(MSVC)
    target_link_options(VioletUI.Canvas.Dx11 PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()
add_custom_command(TARGET VioletUI.Canvas.Dx11 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:VioletUI.Canvas.Dx11>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../../assets/NotoSansSC-Regular.otf"
        "$<TARGET_FILE_DIR:VioletUI.Canvas.Dx11>/assets")
if(BUILD_TESTING)
    add_test(NAME VioletUI.Canvas.Dx11.Smoke COMMAND VioletUI.Canvas.Dx11 --smoke-test)
    set_tests_properties(VioletUI.Canvas.Dx11.Smoke PROPERTIES TIMEOUT 60)
endif()
