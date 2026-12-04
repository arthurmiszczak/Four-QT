cmake_minimum_required(VERSION 3.21)
project(FourQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)   # compile mainwindow.ui (Qt Designer) en ui_mainwindow.h

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

# ---------------------------------------------------------------------
#  PHASE 1 : partie informatique (four simulé)
# ---------------------------------------------------------------------
add_executable(FourQt WIN32
    main.cpp
    mainwindow.cpp  mainwindow.h  mainwindow.ui
    foursimule.cpp  foursimule.h
    four.h
    config.h
)
target_link_libraries(FourQt PRIVATE Qt6::Widgets Qt6::Charts)

if(MSVC)
    target_compile_options(FourQt PRIVATE /utf-8)   # sources en UTF-8 (accents)
endif()

# ---------------------------------------------------------------------
#  PHASE 2 : vraie carte Adlink PCI-9111 (désactivée par défaut)
#  Activer avec le preset "Carte PCI-9111" ou -DFOUR_DASK=ON
# ---------------------------------------------------------------------
option(FOUR_DASK "Phase 2 : utiliser la carte Adlink PCI-9111 (PCIS-DASK)" OFF)

if(FOUR_DASK)
    set(DASK_DIR "C:/ADLINK/PCIS-DASK" CACHE PATH "Dossier d'installation du SDK PCIS-DASK")
    target_sources(FourQt PRIVATE fourdask.cpp fourdask.h config_carte.h)
    target_compile_definitions(FourQt PRIVATE USE_DASK)
    target_include_directories(FourQt PRIVATE "${DASK_DIR}/Include")
    target_link_directories(FourQt PRIVATE "${DASK_DIR}/Lib")
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        target_link_libraries(FourQt PRIVATE PCI-Dask64)   # vérifier le nom exact dans ${DASK_DIR}/Lib
    else()
        target_link_libraries(FourQt PRIVATE PCI-Dask)
    endif()
endif()

# ---------------------------------------------------------------------
#  Copie automatique des DLL Qt à côté de l'exe (windeployqt),
#  pour pouvoir lancer directement depuis Visual Studio.
# ---------------------------------------------------------------------
if(WIN32)
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qmake_exe}" DIRECTORY)
    find_program(WINDEPLOYQT_EXE windeployqt HINTS "${_qt_bin}" NO_DEFAULT_PATH)
    if(WINDEPLOYQT_EXE)
        add_custom_command(TARGET FourQt POST_BUILD
            COMMAND "${WINDEPLOYQT_EXE}" --no-translations "$<TARGET_FILE:FourQt>"
            COMMENT "windeployqt : copie des DLL Qt à côté de FourQt.exe")
    else()
        message(WARNING "windeployqt introuvable : ajoute le dossier bin de Qt au PATH pour lancer l'exe")
    endif()
endif()
