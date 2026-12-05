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
SET(VERSION_PATCH "1")

#SET(VERSION_SUFFIX "")
SET(VERSION "${VERSION_MAJOR}.${VERSION_MINOR}.${VERSION_PATCH}")
IF(VERSION_SUFFIX)
	SET(VERSION "${VERSION}-${VERSION_SUFFIX}")
ENDIF(VERSION_SUFFIX)

# Nelle pubblicazioni la versione e' quella del tag: -DFABARIAGEST_VERSION=3.0.1
SET(FABARIAGEST_VERSION "" CACHE STRING "Versione da usare al posto di quella scritta qui")
IF(FABARIAGEST_VERSION)
	SET(VERSION "${FABARIAGEST_VERSION}")
	STRING(REPLACE "." ";" parti_versione "${VERSION}")
	LIST(GET parti_versione 0 VERSION_MAJOR)
	LIST(GET parti_versione 1 VERSION_MINOR)
	SET(VERSION_PATCH "0")
	LIST(LENGTH parti_versione numero_parti)
	IF(numero_parti GREATER 2)
		LIST(GET parti_versione 2 VERSION_PATCH)
	ENDIF()
ENDIF()

# Progetto GitHub da cui il programma scarica gli aggiornamenti
SET(FABARIAGEST_REPOSITORY "kratos83/FabariaGest" CACHE STRING "Progetto GitHub degli aggiornamenti")

# La versione passa al programma attraverso versione.h
CONFIGURE_FILE(${CMAKE_SOURCE_DIR}/fabaria/versione.h.in ${CMAKE_BINARY_DIR}/versione.h @ONLY)

INCLUDE(DetectMachine)

IF(WIN32)
	SET(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
ENDIF()

IF(FABARIAGEST_BUILD_LINUX AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	SET(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Cartella di installazione" FORCE)
ENDIF()

# Su Linux il programma sta tutto in una cartella; le librerie si trovano accanto ad esso.
# Su Windows e Mac si installa in una cartella di lavoro da cui nasce l'installatore
IF(FABARIAGEST_BUILD_LINUX)
	SET(FABARIAGEST_INSTALL_DIR "/opt/FabariaGest" CACHE PATH "Cartella di installazione su Linux")
ELSE()
	SET(FABARIAGEST_INSTALL_DIR ".")
ENDIF()
IF(FABARIAGEST_BUILD_LINUX)
	SET(LIB_DIR "${FABARIAGEST_INSTALL_DIR}/lib")
	SET(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/lib;$ORIGIN/../lib")
ELSEIF(FABARIAGEST_BUILD_APPLE)
	SET(CMAKE_INSTALL_RPATH "@executable_path/../Frameworks")
ENDIF()


LIST(APPEND CMAKE_PREFIX_PATH "${CMAKE_INSTALL_PREFIX}")


set(QT5 TRUE)
	
message(STATUS "Checking for Qt5...")
find_package(Qt5 REQUIRED Widgets Concurrent Qml Quick QuickWidgets 
              PrintSupport Gui Core Xml Network Sql Svg )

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
SET(CPACK_PACKAGE_VERSION_PATCH "${VERSION_PATCH}")

IF(VERSION_SUFFIX)
	SET(CPACK_PACKAGE_VERSION_PATCH "${VERSION_PATCH}-${VERSION_SUFFIX}")
ENDIF(VERSION_SUFFIX)
SET(CPACK_SOURCE_GENERATOR "TBZ2")
SET(CPACK_SOURCE_PACKAGE_FILE_NAME "FabariaGest-${VERSION_SUFFIX}")
INCLUDE(CPack)
