cmake_minimum_required(VERSION 3.21)
project(JustPrint VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets DBus)
include(CTest)

qt_add_executable(justprint
    src/main.cpp
    src/mainwindow.cpp
    src/captureportal.cpp
    src/annotationcanvas.cpp
    src/icons.cpp
)
target_include_directories(justprint PRIVATE src)
target_link_libraries(justprint PRIVATE Qt6::Widgets Qt6::DBus)

install(TARGETS justprint RUNTIME DESTINATION bin)
install(FILES packaging/org.printlin.justprint.desktop DESTINATION share/applications)
install(FILES packaging/org.printlin.justprint.svg DESTINATION share/icons/hicolor/scalable/apps)
install(FILES packaging/org.printlin.justprint.metainfo.xml DESTINATION share/metainfo)

if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    qt_add_executable(annotationcanvas_test
        tests/annotationcanvas_test.cpp
        src/annotationcanvas.cpp
    )
    target_include_directories(annotationcanvas_test PRIVATE src)
    target_link_libraries(annotationcanvas_test PRIVATE Qt6::Widgets Qt6::Test)
    add_test(NAME annotationcanvas_test COMMAND annotationcanvas_test)
    set_tests_properties(annotationcanvas_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    qt_add_executable(mainwindow_test
        tests/mainwindow_test.cpp
        src/mainwindow.cpp
        src/captureportal.cpp
        src/annotationcanvas.cpp
        src/icons.cpp
    )
    target_include_directories(mainwindow_test PRIVATE src)
    target_link_libraries(mainwindow_test PRIVATE Qt6::Widgets Qt6::DBus Qt6::Test)
    add_test(NAME mainwindow_test COMMAND mainwindow_test)
    set_tests_properties(mainwindow_test PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
