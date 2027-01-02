cmake_minimum_required(VERSION 3.20)
project(BTCPurchaseTracker VERSION 1.7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
include(CTest)

set(IMPORT_SOURCES
    src/importers/jsonimporter.cpp src/importers/jsonimporter.h
    src/importers/robosats.cpp src/importers/robosats.h
    src/importpreview.cpp
)

add_executable(btc-purchase-tracker
    src/main.cpp
    ${IMPORT_SOURCES}
    src/archiveviews.cpp src/archiveviews.h
    src/archiveanalysis.cpp src/archiveanalysis.h
    src/theme.cpp
    src/theme.h
    src/diagnosticlog.cpp
    src/diagnosticlog.h
    src/mainwindow.cpp
    src/mainwindow.h
    src/purchasepricechart.cpp
    src/purchasepricechart.h
    src/startupdialog.cpp
    src/startupdialog.h
    src/folderpicker.h
    src/language.h
    src/currency.h
    src/purchasedialog.cpp
    src/purchasedialog.h
    src/database.cpp
    src/attachments.cpp
    src/attachments.h
    src/backup.cpp
    src/backup.h
    src/database.h
    src/monthlystats.cpp
    src/monthlystats.h
    src/monthlysummarydialog.cpp
    src/monthlysummarydialog.h
    src/searchfilter.cpp
    src/searchfilter.h
    src/csvutils.cpp
    src/inputnumbers.cpp
    src/inputnumbers.h
    src/formatting.h
    src/csvutils.h
    resources/resources.qrc
)

target_link_libraries(btc-purchase-tracker PRIVATE Qt6::Widgets Qt6::Sql)

if(BUILD_TESTING)
    add_executable(btc-purchase-tracker-tests
        tests/tests.cpp
        src/database.cpp
        src/attachments.cpp
        src/attachments.h
        src/backup.cpp
        src/backup.h
        src/database.h
        src/monthlystats.cpp
        src/monthlystats.h
        src/searchfilter.cpp
        src/searchfilter.h
        src/csvutils.cpp
    src/inputnumbers.cpp
    src/inputnumbers.h
    src/formatting.h
        src/csvutils.h
        src/language.h
        src/currency.h
    )
    target_include_directories(btc-purchase-tracker-tests PRIVATE src)
    target_link_libraries(btc-purchase-tracker-tests PRIVATE Qt6::Core Qt6::Sql)
    add_test(NAME btc-purchase-tracker-tests COMMAND btc-purchase-tracker-tests)

    add_executable(btc-purchase-details-tests
        tests/details_tests.cpp
        src/archiveanalysis.cpp src/monthlystats.cpp
        src/importers/jsonimporter.cpp src/importers/robosats.cpp
        src/database.cpp
        src/attachments.cpp
        src/backup.cpp
        src/csvutils.cpp
    src/inputnumbers.cpp
    src/inputnumbers.h
    src/formatting.h
        src/searchfilter.cpp
    )
    target_include_directories(btc-purchase-details-tests PRIVATE src)
    target_link_libraries(btc-purchase-details-tests PRIVATE Qt6::Core Qt6::Sql)
    add_test(NAME btc-purchase-details-tests COMMAND btc-purchase-details-tests)

    add_executable(btc-purchase-dialog-tests
        tests/purchasedialog_tests.cpp
        ${IMPORT_SOURCES}
        src/purchasedialog.cpp
        src/purchasedialog.h
        src/csvutils.cpp
    src/inputnumbers.cpp
    src/inputnumbers.h
    src/formatting.h
        src/database.cpp
        src/attachments.cpp
        src/attachments.h
    )
    target_include_directories(btc-purchase-dialog-tests PRIVATE src)
    target_link_libraries(btc-purchase-dialog-tests PRIVATE Qt6::Widgets Qt6::Sql)
    add_test(NAME btc-purchase-dialog-tests COMMAND btc-purchase-dialog-tests)
    set_tests_properties(btc-purchase-dialog-tests PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 20
    )

    # Exercise the actual first-run flow and chart/table connection with the
    # same sources and embedded icon as the application.
    get_target_property(ui_sources btc-purchase-tracker SOURCES)
    list(REMOVE_ITEM ui_sources src/main.cpp)
    add_executable(btc-purchase-ui-tests tests/ui_tests.cpp ${ui_sources})
    target_include_directories(btc-purchase-ui-tests PRIVATE src)
    target_link_libraries(btc-purchase-ui-tests PRIVATE Qt6::Widgets Qt6::Sql)
    add_test(NAME btc-purchase-ui-tests COMMAND btc-purchase-ui-tests)
    set_tests_properties(btc-purchase-ui-tests PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 90
    )

    add_executable(btc-folder-picker-tests
        tests/folderpicker_tests.cpp
        src/folderpicker.h
        src/startupdialog.cpp
        src/startupdialog.h
        src/theme.cpp
        resources/resources.qrc
    )
    target_include_directories(btc-folder-picker-tests PRIVATE src)
    target_link_libraries(btc-folder-picker-tests PRIVATE Qt6::Widgets)
    add_test(NAME btc-folder-picker-tests COMMAND btc-folder-picker-tests)
    set_tests_properties(btc-folder-picker-tests PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 30
    )
endif()

# Windows-specific packaging details only.
# The application sources remain shared with Linux/macOS.
if(WIN32)
    set_target_properties(btc-purchase-tracker PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    target_sources(btc-purchase-tracker PRIVATE
        windows/app.rc
    )
endif()

if(APPLE)
    set_target_properties(btc-purchase-tracker PROPERTIES
        MACOSX_BUNDLE TRUE
        OUTPUT_NAME "BTC Purchase Tracker"
        MACOSX_BUNDLE_BUNDLE_NAME "BTC Purchase Tracker"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.darkvectordev.btc-purchase-tracker"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "btc-purchase-tracker.icns"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/macos/Info.plist.in"
    )
    set_source_files_properties(macos/btc-purchase-tracker.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources)
    target_sources(btc-purchase-tracker PRIVATE macos/btc-purchase-tracker.icns)
    install(TARGETS btc-purchase-tracker BUNDLE DESTINATION .)
else()
    install(TARGETS btc-purchase-tracker RUNTIME DESTINATION bin)
    install(FILES appimage/btc-purchase-tracker.desktop DESTINATION share/applications)
    install(FILES assets/btc_purchase_tracker_icon.png
            DESTINATION share/icons/hicolor/512x512/apps)
endif()
