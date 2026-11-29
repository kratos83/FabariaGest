CMAKE_MINIMUM_REQUIRED(VERSION 3.10)

PROJECT(fabariagest)

SET(CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake/modules" ${CMAKE_MODULE_PATH})

# Senza un tipo di build esplicito il compilatore non applica ottimizzazioni
IF(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	SET(CMAKE_BUILD_TYPE "Release" CACHE STRING "Tipo di build" FORCE)
ENDIF()

# Rende raggiungibili gli header generati anche compilando fuori dai sorgenti
SET(CMAKE_INCLUDE_CURRENT_DIR ON)

IF(COMMAND CMAKE_POLICY)
	CMAKE_POLICY(SET CMP0005 NEW)
	CMAKE_POLICY(SET CMP0003 NEW)
ENDIF(COMMAND CMAKE_POLICY)

INCLUDE(AddFileDependencies)
INCLUDE(CheckCSourceCompiles)
INCLUDE(CheckIncludeFiles)
INCLUDE(CheckFunctionExists)
INCLUDE(FindPkgConfig)

SET(VERSION_MAJOR "3")
SET(VERSION_MINOR "0")

#SET(VERSION_SUFFIX "")
SET(VERSION "${VERSION_MAJOR}.${VERSION_MINOR}")
IF(VERSION_SUFFIX)
	SET(VERSION "${VERSION}-${VERSION_SUFFIX}")
ENDIF(VERSION_SUFFIX)

# La versione passa al programma attraverso versione.h
CONFIGURE_FILE(${CMAKE_SOURCE_DIR}/fabaria/versione.h.in ${CMAKE_BINARY_DIR}/versione.h @ONLY)

INCLUDE(DetectMachine)


LIST(APPEND CMAKE_PREFIX_PATH "${CMAKE_INSTALL_PREFIX}")


set(QT5 TRUE)
	
message(STATUS "Checking for Qt5...")
find_package(Qt5 REQUIRED Widgets Concurrent Qml Quick QuickWidgets 
              PrintSupport Gui Core Xml Network Sql Svg )

if(FABARIAGEST_BUILD_LINUX)
    message(STATUS "Checking for LSB...")
    find_package(LSB REQUIRED)
ENDIF(FABARIAGEST_BUILD_LINUX)
	
# set compiler flags
SET(WERROR_FLAGS "-Wall -Werror=unused-function -Wno-sign-compare -Wno-strict-overflow")
OPTION(USE_WERROR "Add -werror to the build flags. Stops the build on warnings" OFF)
IF(${USE_WERROR})
   SET(WERROR_FLAGS "${WERROR_FLAGS} -Werror")
ENDIF()

SET(CMAKE_C_FLAGS "${WERROR_FLAGS} ${CMAKE_C_FLAGS}")
SET(CMAKE_CXX_FLAGS "-fno-exceptions ${WERROR_FLAGS} ${CMAKE_CXX_FLAGS}")
SET(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -DFABARIAGEST_DEBUG")
SET(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -DFABARIAGEST_DEBUG")

# make sub-directories
ADD_SUBDIRECTORY(analogclock)
ADD_SUBDIRECTORY(backup_restore_db)
ADD_SUBDIRECTORY(check_database)
ADD_SUBDIRECTORY(smtp)
ADD_SUBDIRECTORY(inventario)
ADD_SUBDIRECTORY(xlsx)
ADD_SUBDIRECTORY(log_man)
ADD_SUBDIRECTORY(initdb)
ADD_SUBDIRECTORY(fabaria)
ADD_SUBDIRECTORY(update)
ADD_SUBDIRECTORY(utility)

#
# add distclean-target
#
ADD_CUSTOM_TARGET(distclean
			COMMAND make clean
			COMMAND rm -rf `find -name cmake_install.cmake` `find -name Makefile` `find -type d -name CMakeFiles` CMakeCache.txt)

#
# display configuration information
#

MESSAGE("\n"
"Installation Summary\n"
"--------------------\n"
"* Install Directory           : ${CMAKE_INSTALL_PREFIX}\n"
"* Build type                  : ${CMAKE_BUILD_TYPE}\n"
"* Platform                    : ${CMAKE_SYSTEM_PROCESSOR} (${Machine})\n"
)

MESSAGE(
"\n"
"-----------------------------------------------------------------\n"
"IMPORTANT:\n"
"after installing missing packages, remove CMakeCache.txt before\n"
"running cmake again!\n"
"-----------------------------------------------------------------\n"
"\n\n")

INCLUDE(InstallRequiredSystemLibraries)
SET(CPACK_PACKAGE_DESCRIPTION_SUMMARY "FABARIAGEST - software aziendale!")
SET(CPACK_PACKAGE_VENDOR "Codelinfoft Developers")

SET(CPACK_PACKAGE_VERSION_MAJOR "${VERSION_MAJOR}")
SET(CPACK_PACKAGE_VERSION_MINOR "${VERSION_MINOR}")

IF(VERSION_SUFFIX)
	SET(CPACK_PACKAGE_VERSION_PATCH "${VERSION_SUFFIX}")
ENDIF(VERSION_SUFFIX)
SET(CPACK_SOURCE_GENERATOR "TBZ2")
SET(CPACK_SOURCE_PACKAGE_FILE_NAME "FabariaGest-${VERSION_SUFFIX}")
INCLUDE(CPack)
