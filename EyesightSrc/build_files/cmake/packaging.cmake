string(TIMESTAMP CURRENT_YEAR "%Y")

set(PROJECT_DESCRIPTION  "Eyesight is a physically based renderer based on Cycles.")
set(PROJECT_COPYRIGHT    "Copyright (C) 2017 KOG")
set(PROJECT_CONTACT      "robobeg@kog.co.kr")
set(PROJECT_VENDOR       "KOG")

if (WITH_BLENDER OR WITH_PLAYER)
set(MAJOR_VERSION ${BLENDER_VERSION_MAJOR})
set(MINOR_VERSION ${BLENDER_VERSION_MINOR})
set(PATCH_VERSION ${BLENDER_VERSION_CHAR_INDEX})
elseif(WITH_CYCLES_STANDALONE)
set(MAJOR_VERSION ${EYESIGHT_VERSION_MAJOR})
set(MINOR_VERSION ${EYESIGHT_VERSION_MINOR})
set(PATCH_VERSION ${EYESIGHT_SUBVERSION})
endif()

set(CPACK_SYSTEM_NAME ${CMAKE_SYSTEM_NAME})
set(CPACK_PACKAGE_DESCRIPTION ${PROJECT_DESCRIPTION})
set(CPACK_PACKAGE_VENDOR ${PROJECT_VENDOR})
set(CPACK_PACKAGE_CONTACT ${PROJECT_CONTACT})
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/COPYING")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
SET(CPACK_PACKAGE_VERSION_MAJOR "${MAJOR_VERSION}")
SET(CPACK_PACKAGE_VERSION_MINOR "${MINOR_VERSION}")
SET(CPACK_PACKAGE_VERSION_PATCH "${PATCH_VERSION}")


# Get the build revision, note that this can get out-of-sync, so for packaging run cmake first.
set(MY_WC_HASH "unknown")
if(EXISTS ${CMAKE_SOURCE_DIR}/.git/)
	find_package(Git)
	if(GIT_FOUND)
		message(STATUS "Found Git: ${GIT_EXECUTABLE}")
		execute_process(COMMAND git rev-parse --short HEAD
		                WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
		                OUTPUT_VARIABLE MY_WC_HASH
		                OUTPUT_STRIP_TRAILING_WHITESPACE
		                ERROR_QUIET)
	endif()
endif()
set(BUILD_REV ${MY_WC_HASH})
unset(MY_WC_HASH)


# Force Package Name
MACRO (TODAY RESULT)
    IF (WIN32)
        EXECUTE_PROCESS(COMMAND "cmd" " /C date /T" OUTPUT_VARIABLE ${RESULT} OUTPUT_STRIP_TRAILING_WHITESPACE)
    ELSEIF(UNIX)
        EXECUTE_PROCESS(COMMAND "date" "+%Y%m%d" OUTPUT_VARIABLE ${RESULT} OUTPUT_STRIP_TRAILING_WHITESPACE)
    ELSE (WIN32)
        MESSAGE(SEND_ERROR "date not implemented")
        SET(${RESULT} 000000)
    ENDIF (WIN32)
ENDMACRO (TODAY)

TODAY(CPACK_DATE)
#execute_process(COMMAND date "+%Y%m%d" OUTPUT_VARIABLE CPACK_DATE OUTPUT_STRIP_TRAILING_WHITESPACE)


if (WITH_BLENDER OR WITH_PLAYER)
    set(PROJECT_NAME_LOWER "eyesightblender")
else()
    string(TOLOWER ${PROJECT_NAME} PROJECT_NAME_LOWER)
endif()
if(MSVC)
	if("${CMAKE_SIZEOF_VOID_P}" EQUAL "8")
		set(PACKAGE_ARCH windows64)
	else()
		set(PACKAGE_ARCH windows32)
	endif()
else(MSVC)
	set(PACKAGE_ARCH ${CMAKE_SYSTEM_PROCESSOR})
endif()

if(CPACK_OVERRIDE_PACKAGENAME)
	set(CPACK_PACKAGE_FILE_NAME ${CPACK_OVERRIDE_PACKAGENAME}-${PACKAGE_ARCH})
else()
	set(CPACK_PACKAGE_FILE_NAME ${PROJECT_NAME_LOWER}-${EYESIGHT_VERSION_MAJOR}.${EYESIGHT_VERSION_MINOR}.${EYESIGHT_SUBVERSION}-svn${CPACK_DATE}.${PACKAGE_ARCH})
endif()

if(CMAKE_SYSTEM_NAME MATCHES "Linux")
	# RPM packages
	include(build_files/cmake/RpmBuild.cmake)
	if(RPMBUILD_FOUND)
		set(CPACK_GENERATOR "RPM")
		set(CPACK_RPM_PACKAGE_RELEASE "git${CPACK_DATE}.${BUILD_REV}")
		set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
#{{ robobeg: 2018-03-05
		#set(CPACK_SET_DESTDIR "true")
		set(CPACK_PACKAGE_RELOCATABLE "false")
		set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/eyesight")
		#set(CPACK_RPM_PACKAGE_LICENSE "GPLv2+ and Apache 2.0")
		set(CPACK_RPM_PACKAGE_LICENSE "All rights reserved")
#}} robobeg: 2018-03-05
		set(CPACK_RPM_PACKAGE_GROUP "Amusements/Multimedia")
#{{ robobeg: 2018-03-05
		#set(CPACK_RPM_USER_BINARY_SPECFILE "${CMAKE_SOURCE_DIR}/build_files/package_spec/rpm/blender.spec.in")
		set(CPACK_RPM_PACKAGE_AUTOREQPROV "true" )
#}} robobeg: 2018-03-05
	endif()
endif()

# Mac Bundle
if(APPLE)
	set(CPACK_GENERATOR "DragNDrop")

	# Libraries are bundled directly
	set(CPACK_PACKAGE_NAME "KOG Eyesight")	
	set(CPACK_COMPONENT_LIBRARIES_HIDDEN TRUE)
	set(CPACK_MONOLITHIC_INSTALL ON)	
endif()

if(WIN32)

	if (WITH_BLENDER OR WITH_PLAYER)
		set(CPACK_PACKAGE_NAME "KOG Eyesight With Blender")
		set(CPACK_PACKAGE_INSTALL_DIRECTORY "KOG Eyesight Blender")
		set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "KOG_Eyesight_Blender")

		set(CPACK_NSIS_MUI_ICON ${CMAKE_SOURCE_DIR}/release/windows/icons/winblender.ico)
		set(CPACK_NSIS_COMPRESSOR "/SOLID lzma")

        set(CPACK_NSIS_CREATE_ICONS_EXTRA
            "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\EyesightBlender.lnk' '$INSTDIR\\\\blender.exe'"
        )

        set(CPACK_NSIS_DELETE_ICONS_EXTRA
           "Delete '$SMPROGRAMS\\\\$START_MENU\\\\EyesightBlender.lnk'"
        )

		set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/release/text/GPL-license.txt)
		set(CPACK_WIX_PRODUCT_ICON ${CMAKE_SOURCE_DIR}/release/windows/icons/winblender.ico)
		set(CPACK_WIX_UPGRADE_GUID "172FA284-DD44-49D5-843D-8ECC144EC6C8")

		set(CPACK_WIX_TEMPLATE ${LIBDIR}/package/installer_wix/WIX.template)
		set(CPACK_WIX_UI_BANNER ${LIBDIR}/package/installer_wix/WIX_UI_BANNER.bmp)
		set(CPACK_WIX_UI_DIALOG ${LIBDIR}/package/installer_wix/WIX_UI_DIALOG.bmp)

		#force lzma instead of deflate
		set(CPACK_WIX_LIGHT_EXTRA_FLAGS -dcl:high)

	elseif (WITH_CYCLES_STANDALONE)
		if (CMAKE_CL_64)
		    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
		else()
		    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES")
		endif()
		set(CPACK_PACKAGE_NAME "KOG Eyesight")
		set(CPACK_NSIS_DISPLAY_NAME "KOG Eyesight")		
		set(CPACK_NSIS_PACKAGE_NAME "KOG Eyesight")
		#set(CPACK_PACKAGE_INSTALL_DIRECTORY "Stud.io\\\\PhotoRealisticRenderer")
		set(CPACK_PACKAGE_INSTALL_DIRECTORY "KOG Eyesight")
		set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "KOG_Eyesight")
		set(CPACK_MONOLITHIC_INSTALL ON)

		set(CPACK_NSIS_MUI_ICON ${CMAKE_SOURCE_DIR}/release/windows/icons/wineyesight.ico)
		set(CPACK_NSIS_COMPRESSOR "/SOLID lzma")

        set(CPACK_NSIS_CREATE_ICONS_EXTRA
            "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\Eyesight.lnk' '$INSTDIR\\\\eyesight.exe'"
        )

        set(CPACK_NSIS_DELETE_ICONS_EXTRA
           "Delete '$SMPROGRAMS\\\\$START_MENU\\\\Eyesight.lnk'"
        )

		#set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/intern/cycles/doc/license/Apache_2.0.txt)
		set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_SOURCE_DIR}/intern/cycles/doc/license/COPYING.txt)
		set(CPACK_WIX_PRODUCT_ICON ${CMAKE_SOURCE_DIR}/release/windows/icons/wineyesight.ico)
		set(CPACK_WIX_UPGRADE_GUID "B36C0E80-F400-4C38-B4EB-3990599750BF")

		set(CPACK_WIX_TEMPLATE ${LIBDIR}/package/installer_wix/WIX.template)
		set(CPACK_WIX_UI_BANNER ${LIBDIR}/package/installer_wix/WIX_UI_BANNER.bmp)
		set(CPACK_WIX_UI_DIALOG ${LIBDIR}/package/installer_wix/WIX_UI_DIALOG.bmp)

		#force lzma instead of deflate
		set(CPACK_WIX_LIGHT_EXTRA_FLAGS -dcl:high)
	endif()
endif()

set(CPACK_PACKAGE_EXECUTABLES "Eyesight" "Eyesight")
set(CPACK_CREATE_DESKTOP_LINKS "Eyesight" "Eyesight")

include(CPack)

# Target for build_archive.py script, to automatically pass along
# version, revision, platform, build directory
macro(add_package_archive packagename extension)
	set(build_archive python ${CMAKE_SOURCE_DIR}/build_files/package_spec/build_archive.py)
	set(package_output ${CMAKE_BINARY_DIR}/release/${packagename}.${extension})

	add_custom_target(package_archive DEPENDS ${package_output})

	add_custom_command(
		OUTPUT ${package_output}
		COMMAND ${build_archive} ${packagename} ${extension} bin release
		WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
	unset(build_archive)
	unset(package_output)
endmacro()

if(APPLE)
	add_package_archive(
		"${PROJECT_NAME}-${BLENDER_VERSION}-${BUILD_REV}-OSX-${CMAKE_OSX_ARCHITECTURES}"
		"zip")
elseif(UNIX)
	# platform name could be tweaked, to include glibc, and ensure processor is correct (i386 vs i686)
	string(TOLOWER ${CMAKE_SYSTEM_NAME} PACKAGE_SYSTEM_NAME)

	add_package_archive(
		"${PROJECT_NAME}-${BLENDER_VERSION}-${BUILD_REV}-${PACKAGE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
		"tar.bz2")
endif()

unset(MAJOR_VERSION)
unset(MINOR_VERSION)
unset(PATCH_VERSION)

unset(BUILD_REV)
