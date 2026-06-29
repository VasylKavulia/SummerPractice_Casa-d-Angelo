cmake_minimum_required(VERSION 3.16)

project(Casa_dAngelo VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql Charts)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql Charts)

set(PROJECT_SOURCES
        main.cpp
        theme.h
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        database/databasemanager.h
        database/databasemanager.cpp
        # Stage 2: OOP-модель (Entity + 6 сутностей + утиліти)
        models/entity.h
        models/client.h
        models/client.cpp
        models/insurancetype.h
        models/insurancetype.cpp
        models/policy.h
        models/policy.cpp
        models/payment.h
        models/payment.cpp
        models/claim.h
        models/claim.cpp
        models/user.h
        models/user.cpp
        models/modelsutils.h
        # Stage 3: Автентифікація (вхід / реєстрація / ролі)
        sessioncontext.h
        loginform.h
        loginform.cpp
        loginform.ui
        registerform.h
        registerform.cpp
        registerform.ui
        # Stage 4: Головне вікно + AboutDialog
        aboutdialog.h
        aboutdialog.cpp
        aboutdialog.ui
        # Stage 5: CRUD-діалоги
        clientdialog.h
        clientdialog.cpp
        clientdialog.ui
        insurancetypedialog.h
        insurancetypedialog.cpp
        insurancetypedialog.ui
        policydialog.h
        policydialog.cpp
        policydialog.ui
        paymentdialog.h
        paymentdialog.cpp
        paymentdialog.ui
        claimdialog.h
        claimdialog.cpp
        claimdialog.ui
        userdialog.h
        userdialog.cpp
        userdialog.ui
        # Stage 6: Статистика (QtCharts)
        statsdialog.h
        statsdialog.cpp
        statsdialog.ui
        # Прихований режим Casa Nostra (пасхалка)
        mafiadialog.h
        mafiadialog.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Casa_dAngelo
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET Casa_dAngelo APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(Casa_dAngelo SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(Casa_dAngelo
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(Casa_dAngelo PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql Qt${QT_VERSION_MAJOR}::Charts)

# Корінь проєкту як include-директорія, щоб #include "models/..." і
# #include "database/..." працювали з будь-якого підкаталогу
target_include_directories(Casa_dAngelo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.Casa_dAngelo)
endif()
set_target_properties(Casa_dAngelo PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS Casa_dAngelo
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Casa_dAngelo)
endif()
