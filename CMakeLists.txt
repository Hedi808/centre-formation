cmake_minimum_required(VERSION 3.19)

project(CentreFormation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    Qml
    Quick
    QuickWidgets
    Graphs
)

qt_standard_project_setup()

qt_add_executable(CentreFormation
    WIN32
    MACOSX_BUNDLE

    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    resources/resources.qrc
    database/databaseconnection.cpp
    database/databaseconnection.h
    entities/cours.cpp
    entities/cours.h
    entities/salle.cpp
    entities/salle.h
    services/pdfservice.cpp
    services/pdfservice.h
    services/statisticsservice.cpp
    services/statisticsservice.h
    ui/courspage.cpp
    ui/courspage.h
    ui/courspage.ui
    ui/sallespage.cpp
    ui/sallespage.h
    ui/sallespage.ui
    ui/statisticschartwidget.cpp
    ui/statisticschartwidget.h
    ui/statisticspage.cpp
    ui/statisticspage.h
)

target_include_directories(CentreFormation
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(CentreFormation
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Sql
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickWidgets
        Qt6::Graphs
)

install(TARGETS CentreFormation
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET CentreFormation
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})
