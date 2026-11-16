# CMakeLists.txt: Qt Test suites for the services and the QML integration.
project(alarm-clock-tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Test Quick Multimedia Network)

# One test executable per suite, linked against the shared service library.
# add_service_test(Name [EXTRA_SOURCES ...] [RESOURCES])
#   Name       -> tests/tst_<Name>.cpp, CTest name <Name>
#   RESOURCES  -> also embed the icon font and the default alarm sound (qrc)
function(add_service_test name)
    cmake_parse_arguments(ARG "RESOURCES" "" "EXTRA_SOURCES" ${ARGN})
    qt_add_executable(tst_${name} tst_${name}.cpp ${ARG_EXTRA_SOURCES})
    target_link_libraries(tst_${name} PRIVATE alarmclock_core Qt6::Test)
    if(ARG_RESOURCES)
        qt_add_resources(tst_${name} "icon-font"
            PREFIX "/"
            BASE "${CMAKE_SOURCE_DIR}/app"
            FILES "../app/fonts/fa-solid-900.ttf"
        )
        qt_add_resources(tst_${name} "alarm-sounds"
            PREFIX "/"
            BASE "${CMAKE_SOURCE_DIR}/app"
            FILES "../app/sounds/alarm.wav"
        )
    endif()
    add_test(NAME ${name} COMMAND tst_${name})
endfunction()

add_service_test(AlarmService)
add_service_test(AppSettings)
add_service_test(LayoutService)
add_service_test(RssService)
add_service_test(RadioBrowserService)
add_service_test(WeatherService)
add_service_test(TimeZoneService)
add_service_test(SoundService RESOURCES)
add_service_test(SoundLibrary)
add_service_test(BacklightService)

# QML tests: load Main.qml from the app's QML module (qrc) like main.cpp does
# and drive the real services through the UI. Need the runtime QML modules
# (QtQuick, Qt.labs.folderlistmodel) installed, the CI compile gate installs them.
foreach(suite QmlWidgets QmlSettings QmlAlarm)
    add_service_test(${suite})
    target_compile_definitions(tst_${suite} PRIVATE
        RAIN_TEST_DIR="${CMAKE_SOURCE_DIR}/sounds/rain")
    target_link_libraries(tst_${suite} PRIVATE alarmclock_ui alarmclock_uiplugin Qt6::Quick)
endforeach()
