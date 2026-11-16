# CMakeLists.txt: Build of the alarm-clock Qt app (sources, QML module, resources).
cmake_minimum_required(VERSION 3.21)

project(alarm-clock VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# compile_commands.json for clangd / VS Code IntelliSense (copied to the repo
# root by the "cmake.copyCompileCommands" setting in .vscode/settings.json).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia Network)

qt_standard_project_setup()

# QTP0004 (qmldir requirement) exists since Qt 6.5 - newer Qt warns on every
# configure without it. (Qt policies are not visible to if(POLICY ...), hence
# the version check, on Qt < 6.5 the policy/warning doesn't exist.)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    qt_policy(SET QTP0004 NEW)
endif()

# All C++ services live in a static library, so the app and the tests link the
# same code (no source lists copied into tests/CMakeLists.txt).
qt_add_library(alarmclock_core STATIC
    src/Alarm.hpp
    src/AlarmListModel.cpp
    src/AlarmListModel.hpp
    src/AlarmService.cpp
    src/AlarmService.hpp
    src/AppConfig.cpp
    src/AppConfig.hpp
    src/AppSettings.cpp
    src/AppSettings.hpp
    src/AsyncResource.cpp
    src/AsyncResource.hpp
    src/BacklightDevice.cpp
    src/BacklightDevice.hpp
    src/BacklightSchedule.cpp
    src/BacklightSchedule.hpp
    src/BacklightService.cpp
    src/BacklightService.hpp
    src/JsonStore.cpp
    src/JsonStore.hpp
    src/LayoutService.cpp
    src/LayoutService.hpp
    src/RadioBrowserService.cpp
    src/RadioBrowserService.hpp
    src/RssService.cpp
    src/RssService.hpp
    src/ScreenshotTrigger.cpp
    src/ScreenshotTrigger.hpp
    src/SoundLibrary.cpp
    src/SoundLibrary.hpp
    src/SoundService.cpp
    src/SoundService.hpp
    src/TimeService.cpp
    src/TimeService.hpp
    src/TimeZoneHelper.cpp
    src/TimeZoneHelper.hpp
    src/TimeZoneService.cpp
    src/TimeZoneService.hpp
    src/WeatherService.cpp
    src/WeatherService.hpp
    src/Weekdays.hpp
)
target_include_directories(alarmclock_core PUBLIC src)
target_link_libraries(alarmclock_core PUBLIC Qt6::Quick Qt6::Multimedia Qt6::Network)
# Dev runs (non-Release) also find the rain sounds in the source tree. Only
# when it exists: the Docker build compiles app/ alone.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../sounds/rain")
    target_compile_definitions(alarmclock_core PRIVATE
        $<$<NOT:$<CONFIG:Release>>:ALARMCLOCK_SOURCE_RAIN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../sounds/rain">)
endif()

# The UI is a static QML module (URI AlarmClock). The app and the QML tests
# link the same module and load Main.qml from qrc.
set_source_files_properties(qml/Theme.qml qml/Format.qml qml/WeatherCode.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(alarmclock_ui
    STATIC
    URI AlarmClock
    VERSION 1.0
    RESOURCE_PREFIX "/"
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/AlarmClock"
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/Format.qml
        qml/WeatherCode.qml
        qml/SettingsPage.qml
        qml/ClockSettingsPage.qml
        qml/WeatherSettingsPage.qml
        qml/RadioSettingsPage.qml
        qml/RssSettingsPage.qml
        qml/VolumeSettingsPage.qml
        qml/BrightnessSettingsPage.qml
        qml/RainSettingsPage.qml
        qml/Chip.qml
        qml/ActionButton.qml
        qml/ChevronButton.qml
        qml/StepperColumn.qml
        qml/TimeStepper.qml
        qml/AlarmRow.qml
        qml/Icon.qml
        qml/BarWidget.qml
        qml/AlarmWidget.qml
        qml/AlarmConfigureWidget.qml
        qml/FileBrowser.qml
        qml/OnScreenKeyboard.qml
        qml/WeatherWidget.qml
        qml/FlowWidget.qml
        qml/RadioWidget.qml
        qml/RssWidget.qml
        qml/Card.qml
        qml/MediaCard.qml
        qml/SectionLabel.qml
        qml/SettingsRow.qml
        qml/IconButton.qml
        qml/SliderCard.qml
        qml/TimeRow.qml
        qml/RainWidget.qml
        qml/SleepWidget.qml
        qml/ToggleSwitch.qml
        qml/VolumeSlider.qml
        qml/SettingsTextField.qml
        qml/WidgetSettings.qml
        qml/WidgetPicker.qml
)
target_link_libraries(alarmclock_ui PUBLIC alarmclock_core)

# Default alarm sound, embedded as qrc:/sounds/alarm.wav (used by the
# AlarmConfigureWidget "Default sound" button, user sounds come from the
# file browser, default folder see ALARMCLOCK_SOUND_FOLDER in main.cpp).
# PREFIX "/" + path "sounds/alarm.wav" -> resource qrc:/sounds/alarm.wav
# (with PREFIX "/sounds" the alias would become "sounds/alarm.wav" and the
# qrc path would wrongly be qrc:/sounds/sounds/alarm.wav).
qt_add_resources(alarmclock_ui "alarm-sounds"
    PREFIX "/"
    FILES
        sounds/alarm.wav
)

# Font Awesome 6 Free solid - icon font for the UI (no emojis), embedded as
# qrc:/fonts/fa-solid-900.ttf. License: app/fonts/OFL.txt (CC BY 4.0 / OFL).
qt_add_resources(alarmclock_ui "icon-font"
    PREFIX "/"
    FILES
        fonts/fa-solid-900.ttf
)

qt_add_executable(alarm-clock
    src/main.cpp
)
target_link_libraries(alarm-clock PRIVATE alarmclock_ui alarmclock_uiplugin)

# QML/JS remote debugging (-qmljsdebugger=port:...) only activates when
# QT_QML_DEBUG is defined - a CMake Debug build does NOT set it automatically
# (unlike qmake). Without this, "Pi: attach QML" silently never connects.
target_compile_definitions(alarm-clock PRIVATE $<$<CONFIG:Debug>:QT_QML_DEBUG>)
target_compile_definitions(alarm-clock PRIVATE APP_VERSION="${PROJECT_VERSION}")
