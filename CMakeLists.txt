cmake_minimum_required(VERSION 3.25)
project(aetherion-welcome VERSION 1.0.13 DESCRIPTION "Aetherion Linux Welcome Center" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Network)
qt_standard_project_setup()

qt_add_executable(aetherion-welcome
    app/main.cpp
    app/config.hpp
    app/i18n.hpp       app/i18n.cpp
    app/widgets.hpp    app/widgets.cpp
    app/system.hpp     app/system.cpp
    app/taskrunner.hpp app/taskrunner.cpp
    app/pages.hpp      app/pages.cpp
    app/mainwindow.hpp app/mainwindow.cpp
    app/search.hpp     app/search.cpp
    app/preview.hpp    app/preview.cpp
    app/news.hpp       app/news.cpp
    app/tools.hpp      app/tools.cpp
    app/catalog.hpp    app/catalog.cpp
    app/health.hpp     app/health.cpp
    app/notifier.hpp   app/notifier.cpp
    app/logfile.hpp    app/logfile.cpp
    app/wizard.hpp     app/wizard.cpp
    app/help.hpp       app/help.cpp
    app/services.hpp   app/services.cpp
    app/dialogs.hpp    app/dialogs.cpp
    app/fixdialogs.hpp app/fixdialogs.cpp
    app/logdialog.hpp  app/logdialog.cpp
    app/servicesdialog.hpp app/servicesdialog.cpp
    app/targets.hpp
)

target_compile_options(aetherion-welcome PRIVATE -Wall -Wextra -Wpedantic)
target_compile_definitions(aetherion-welcome PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    HELPER_DIR="/usr/lib/aetherion-welcome")
target_link_libraries(aetherion-welcome PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network)

qt_add_resources(aetherion-welcome "assets"
    PREFIX "/"
    BASE data
    FILES data/aetherion-welcome.svg data/apps.json)

install(TARGETS aetherion-welcome RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS tools/make-repo.sh DESTINATION ${CMAKE_INSTALL_DATADIR}/aetherion-welcome)
install(FILES data/apps.json DESTINATION ${CMAKE_INSTALL_DATADIR}/aetherion-welcome)
install(PROGRAMS helper/aetherion-helper helper/aetherion-helper-system helper/aetherion-build-yay
        DESTINATION lib/aetherion-welcome)
install(FILES helper/aetherion-lib DESTINATION lib/aetherion-welcome)
install(FILES helper/org.aetherion.welcome.policy
        DESTINATION ${CMAKE_INSTALL_DATADIR}/polkit-1/actions)
install(FILES data/aetherion-welcome.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/autostart/aetherion-welcome.desktop
        DESTINATION /etc/xdg/autostart)
install(FILES data/aetherion-welcome.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

include(CTest)
if(BUILD_TESTING)
    qt_add_executable(test_news tests/test_news.cpp app/news.hpp app/news.cpp)
    target_include_directories(test_news PRIVATE app)
    target_compile_options(test_news PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(test_news PRIVATE Qt6::Core Qt6::Network)
    qt_add_executable(test_notifier tests/test_notifier.cpp app/notifier.hpp app/notifier.cpp
                      app/i18n.hpp app/i18n.cpp app/widgets.hpp app/widgets.cpp app/help.hpp app/help.cpp)
    target_include_directories(test_notifier PRIVATE app)
    target_compile_options(test_notifier PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(test_notifier PRIVATE Qt6::Widgets)
    add_test(NAME update_notifier COMMAND test_notifier)
    add_test(NAME news_parser COMMAND test_news)
    # Every option of the program must have a "?" help text (see help.cpp and data/apps.json).
    add_test(NAME help_texts COMMAND aetherion-welcome --check-help)
    set_tests_properties(help_texts PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;HOME=${CMAKE_BINARY_DIR}/test-home;XDG_RUNTIME_DIR=${CMAKE_BINARY_DIR}/test-home"
        TIMEOUT 60)
    qt_add_executable(test_services tests/test_services.cpp app/services.hpp app/services.cpp)
    target_include_directories(test_services PRIVATE app)
    target_compile_options(test_services PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(test_services PRIVATE Qt6::Core)
    add_test(NAME service_list COMMAND test_services)
    qt_add_executable(test_catalog tests/test_catalog.cpp app/catalog.hpp app/catalog.cpp app/i18n.hpp app/i18n.cpp)
    target_include_directories(test_catalog PRIVATE app)
    target_compile_options(test_catalog PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(test_catalog PRIVATE Qt6::Core)
    add_test(NAME app_catalog
             COMMAND test_catalog ${CMAKE_CURRENT_SOURCE_DIR}/data/apps.json
                     ${CMAKE_CURRENT_SOURCE_DIR}/tests/packages.txt)
    add_test(NAME root_helper
             COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_helper.sh
                     ${CMAKE_CURRENT_SOURCE_DIR}/helper)
endif()
