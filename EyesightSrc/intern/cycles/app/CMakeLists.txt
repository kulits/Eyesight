
set(INC
	..
	../../glew-mx
)

set(INC_SYS
)


if(WITH_CYCLES_OPENGL)
	list(APPEND INC_SYS
		${GLEW_INCLUDE_DIR}
	)
endif()

#{{ robobeg : 2017-10-16
if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI)
	if(WITH_ANTTWEAKBAR)
		list(APPEND INC_SYS ${ANTTWEAKBAR_INCLUDE_DIRS})
		add_definitions(-DWITH_ANTTWEAKBAR)
	endif()
endif()
#}} robobeg : 2017-10-16



# NOTE: LIBRARIES contains all the libraries which are common
# across release and debug build types, stored in a linking order.
set(LIBRARIES
	cycles_device
	cycles_kernel
	cycles_render
	cycles_bvh
	cycles_subd
	cycles_graph
#{{ robobeg : 2017-10-30
	cycles_postprocess
#}} robobeg : 2017-10-30
#{{ robobeg : 2017-11-09
	cycles_collada
#}} robobeg : 2017-11-09
	cycles_util
#{{ robobeg: 2018-03-07
	#${BLENDER_GL_LIBRARIES}
	#${CYCLES_APP_GLEW_LIBRARY}
#}} robobeg: 2018-03-07
	${PNG_LIBRARIES}
	${JPEG_LIBRARIES}
	${ZLIB_LIBRARIES}
	${TIFF_LIBRARY}
	${PTHREADS_LIBRARIES}
	extern_clew
)

#{{ robobeg: 2018-03-07
if(WITH_CYCLES_OPENGL)
	list(APPEND LIBRARIES ${BLENDER_GL_LIBRARIES} ${CYCLES_APP_GLEW_LIBRARY})
endif()
#}} robobeg: 2018-03-07

if(WITH_CYCLES_STANDALONE)

	if(WITH_CODEC_GIF)
		list(APPEND LIBRARIES ${GIFLIB_LIBRARIES})
	endif()

	list(APPEND LIBRARIES cycles_movie)
	if(WITH_CODEC_FFMPEG)
		list(APPEND LIBRARIES ${FFMPEG_LIBRARIES})
	endif()
endif()


#{{ robobeg : 2017-10-16
if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI)

	list(APPEND INC_SYS ${JPEG_INCLUDE_DIR})

	if(WITH_ANTTWEAKBAR)
		list(APPEND LIBRARIES ${ANTTWEAKBAR_LIBRARIES})
	endif()


endif()

#}} robobeg : 2017-10-16

#{{ robobeg: 2018-03-06
if(WITH_CYCLES_DEVICE_CUDA)
#}} robobeg: 2018-03-06
	add_definitions(-DWITH_CYCLES_DEVICE_CUDA)
	if(WITH_CUDA_DYNLOAD)
		list(APPEND LIBRARIES extern_cuew)
		list(APPEND INC
			../../../extern/cuew/include
		)
		add_definitions(-DWITH_CUDA_DYNLOAD)
	else()
		list(APPEND LIBRARIES ${CUDA_CUDA_LIBRARY})
	endif()
#{{ robobeg: 2018-03-06
endif()
#}} robobeg: 2018-03-06
#{{ robobeg: 2018-04-11
if (WITH_OPENCL)
	add_definitions(-DWITH_OPENCL)
endif()
#}} robobeg: 2018-04-11

if(WITH_CYCLES_OSL)
	list(APPEND LIBRARIES cycles_kernel_osl)
endif()

#{{ robobeg: 2018-03-02
#if(NOT CYCLES_STANDALONE_REPOSITORY)
#	list(APPEND LIBRARIES bf_intern_glew_mx bf_intern_guardedalloc)
#endif()
if( WITH_BLENDER OR WITH_PLAYER )
	list(APPEND LIBRARIES bf_intern_glew_mx bf_intern_guardedalloc)
endif()
#}} robobeg: 2018-03-02

if(WITH_CYCLES_LOGGING)
	list(APPEND LIBRARIES
		${GLOG_LIBRARIES}
		${GFLAGS_LIBRARIES}
	)
endif()

if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI)
	list(APPEND LIBRARIES ${GLUT_LIBRARIES})
endif()

if(WITH_CYCLES_STANDALONE)
	list(APPEND INC_SYS
		${OPENCOLLADA_INCLUDE_DIRS}
		${PCRE_INCLUDE_DIRS}
	)

	if(WITH_OPENCOLLADA)
		link_directories(${OPENCOLLADA_LIBPATH})
	endif()

	#list(APPEND LIBRARIES ${OPENCOLLADA_LIBRARIES} ${PCRE_LIBRARIES})
endif()

# Common configuration.

link_directories(${OPENIMAGEIO_LIBPATH}
                 ${BOOST_LIBPATH}
                 ${PNG_LIBPATH}
                 ${JPEG_LIBPATH}
                 ${ZLIB_LIBPATH}
                 ${TIFF_LIBPATH}
                 ${OPENEXR_LIBPATH})

add_definitions(${GL_DEFINITIONS})

include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

# Make sure given target is linked against proper libraries
# which varies across debug and release build types.
#
# This will also make sure dependencies of that libraries
# are sent to the linker after them.
#
# TODO(sergey): Think of a better place for this?
macro(cycles_target_link_libraries target)
	target_link_libraries(${target} ${LIBRARIES})
	if(WITH_CYCLES_OSL)
		target_link_libraries(${target} ${OSL_LIBRARIES} ${LLVM_LIBRARIES})
	endif()
	if(WITH_CYCLES_OPENSUBDIV)
		target_link_libraries(${target} ${OPENSUBDIV_LIBRARIES})
	endif()
	target_link_libraries(
		${target}
		${OPENIMAGEIO_LIBRARIES}
		${OPENEXR_LIBRARIES}
		${PUGIXML_LIBRARIES}
		${BOOST_LIBRARIES}
		${CMAKE_DL_LIBS}
		${PLATFORM_LINKLIBS}
	)
	if(WITH_OPENCOLLADA)
		if(WIN32 AND NOT UNIX)
			file_list_suffix(OPENCOLLADA_LIBRARIES_DEBUG "${OPENCOLLADA_LIBRARIES}" "_d")
			target_link_libraries_debug(${target} "${OPENCOLLADA_LIBRARIES_DEBUG}")
			target_link_libraries_optimized(${target} "${OPENCOLLADA_LIBRARIES}")
			unset(OPENCOLLADA_LIBRARIES_DEBUG)

			file_list_suffix(PCRE_LIBRARIES_DEBUG "${PCRE_LIBRARIES}" "_d")
			target_link_libraries_debug(${target} "${PCRE_LIBRARIES_DEBUG}")
			target_link_libraries_optimized(${target} "${PCRE_LIBRARIES}")
			unset(PCRE_LIBRARIES_DEBUG)

			if(EXPAT_LIB)
				file_list_suffix(EXPAT_LIB_DEBUG "${EXPAT_LIB}" "_d")
				target_link_libraries_debug(${target} "${EXPAT_LIB_DEBUG}")
				target_link_libraries_optimized(${target} "${EXPAT_LIB}")
				unset(EXPAT_LIB_DEBUG)
			endif()
		else()
			target_link_libraries(
				${target}
				${OPENCOLLADA_LIBRARIES}
				${PCRE_LIBRARIES}
				${XML2_LIBRARIES}
				${EXPAT_LIB}
			)
		endif()
	endif()
	if(WITH_CODEC_FFMPEG)
		if(APPLE)
			target_link_libraries( ${target} "-framework AudioToolbox" )
		endif()
	endif()

endmacro()

# Application build targets

if(WIN32 AND NOT UNIX)
	if(WITH_CYCLES_STANDALONE)
		set(SRC
			xml2klmconv.cpp
		)
		add_executable(xml2klmconv ${SRC})
		cycles_target_link_libraries(xml2klmconv)
		unset(SRC)

		#add_custom_command(
		#	OUTPUT
		#		${CMAKE_CURRENT_BINARY_DIR}/settings.khm
		#	COMMAND
		#		"$<TARGET_FILE:xml2klmconv>" ${CMAKE_SOURCE_DIR}/release/datafiles/settings.xml ${CMAKE_CURRENT_BINARY_DIR}/settings.khm
		#	DEPENDS 
		#		xml2klmconv
		#		${CMAKE_SOURCE_DIR}/release/datafiles/settings.xml
		#	COMMENT
		#		"convert settings.xml to settings.khm"
		#	VERBATIM
		#)

		#add_custom_target(settings_khm
		#	DEPENDS
		#		${CMAKE_CURRENT_BINARY_DIR}/settings.khm
		#		${CMAKE_CURRENT_BINARY_DIR}/settings.xml
		#)
	endif()
endif()



if(WITH_CYCLES_STANDALONE)
	
	set(SRC
		eyesight_version.h
		eyesight_standalone_defines.h
		eyesight_standalone.h
		eyesight_standalone.cpp
		eyesight_xml.cpp
		eyesight_xml.h
		mesh_data.cpp
		ConvertUTF.c
#{{ robobeg: 2017-09-18
		#DAE2OgreOgreWriter.h
		#DAE2OgreOgreWriter.cpp
		#DAE2OgrePrerequisites.h
		#DAE2OgreStableHeaders.h
#}} robobeg: 2017-09-18
	)

	if(WITH_CYCLES_STANDALONE_GUI)
		list(APPEND SRC
			eyesight_ui_base.cpp
			eyesight_ui_base.h
			eyesight_ui.cpp
			eyesight_ui.h
			tinyfiledialogs.cpp
			tinyfiledialogs.h
			SimpleIni.h
			ConvertUTF.h
		)
	endif()

# MSVC 2010 gives linking errors with the manifest
	if(WIN32 AND NOT UNIX)
		string(SUBSTRING ${EYESIGHT_VERSION} 0 1 ever1)
		string(SUBSTRING ${EYESIGHT_VERSION} 2 1 ever2)
		string(SUBSTRING ${EYESIGHT_VERSION} 3 1 ever3)
		add_definitions(
			-DEYESIGHT_VER_RC_STR=${EYESIGHT_VERSION}
			-DEYESIGHT_VER_RC_1=${ever1}
			-DEYESIGHT_VER_RC_2=${ever2}
			-DEYESIGHT_VER_RC_3=${ever3}
			-DEYESIGHT_VER_RC_4=0
		)

		list(APPEND SRC
			${CMAKE_SOURCE_DIR}/release/windows/icons/wineyesight.rc
		)
	endif()

    if (APPLE)
        add_executable(eyesight MACOSX_BUNDLE ${SRC})
        set_target_properties(eyesight PROPERTIES
            MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/build_files/cmake/Modules/MacOSXBundleInfo.plist.in )
    else()
        add_executable(eyesight ${SRC})
    endif()
	cycles_target_link_libraries(eyesight)
	#add_dependencies(eyesight settings_khm)

	if(WIN32 AND NOT UNIX)
		install(TARGETS eyesight
				COMPONENT Eyesight
				DESTINATION ".")

		if(NOT WITH_BLENDER)

			if(CMAKE_CL_64)
				set(_WIN_PLATFORM x64)
			else()
				set(_WIN_PLATFORM x86)
			endif()

			if(MSVC)
				install(
					FILES ${LIBDIR}/pthreads/lib/pthreadVC2.dll
					DESTINATION "."
				)
			endif()	

			if(MSVC12_REDIST_DIR)
				install(
					FILES
						${MSVC12_REDIST_DIR}/${_WIN_PLATFORM}/Microsoft.VC120.CRT/msvcp120.dll
						${MSVC12_REDIST_DIR}/${_WIN_PLATFORM}/Microsoft.VC120.CRT/msvcr120.dll
					DESTINATION "."
				)
			endif()

			if (WITH_CODEC_FFMPEG)
				install(
					FILES
						${LIBDIR}/ffmpeg/lib/avcodec-58.dll
						${LIBDIR}/ffmpeg/lib/avdevice-58.dll
						${LIBDIR}/ffmpeg/lib/avfilter-7.dll
						${LIBDIR}/ffmpeg/lib/avformat-58.dll
						${LIBDIR}/ffmpeg/lib/avutil-56.dll
						${LIBDIR}/ffmpeg/lib/swscale-5.dll
						${LIBDIR}/ffmpeg/lib/swresample-3.dll
						${LIBDIR}/ffmpeg/lib/ffmpeg.exe
					DESTINATION "."
				)
			endif()

	
			if(MSVC14_REDIST_DIR)
				set(KITSDIRx86 "$ENV{${ProgramFilesX86_NAME}}/Windows Kits/10/")
				set(KITSDIR "$ENV{ProgramFiles}/Windows Kits/10/")
				if(IS_DIRECTORY ${KITSDIR})
					set(KITSPATH "${KITSDIR}/Redist/ucrt/DLLs/${_WIN_PLATFORM}")
				else()
					if(IS_DIRECTORY ${KITSDIRx86})
						set(KITSPATH "${KITSDIRx86}/Redist/ucrt/DLLs/${_WIN_PLATFORM}")
					else()
						message(FATAL_ERROR "Windows 10 SDK directory not found")
					endif()
				endif()
				FILE(TO_CMAKE_PATH  ${KITSPATH} KITSPATH)
				install(
					FILES
						${KITSPATH}/api-ms-win-core-file-l1-2-0.dll
						${KITSPATH}/api-ms-win-core-file-l2-1-0.dll
						${KITSPATH}/api-ms-win-core-localization-l1-2-0.dll
						${KITSPATH}/api-ms-win-core-processthreads-l1-1-0.dll
						${KITSPATH}/api-ms-win-core-processthreads-l1-1-1.dll
						${KITSPATH}/api-ms-win-core-synch-l1-1-0.dll
						${KITSPATH}/api-ms-win-core-synch-l1-2-0.dll
						${KITSPATH}/api-ms-win-core-timezone-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-conio-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-convert-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-environment-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-filesystem-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-heap-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-locale-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-math-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-process-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-runtime-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-stdio-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-string-l1-1-0.dll
						${KITSPATH}/api-ms-win-crt-time-l1-1-0.dll
						${KITSPATH}/ucrtbase.dll
						${MSVC14_REDIST_DIR}/${_WIN_PLATFORM}/Microsoft.VC140.CRT/vcruntime140.dll
					DESTINATION "."
				)
			endif()

		endif()

	elseif(APPLE)
	
		install(TARGETS eyesight
				COMPONENT Eyesight
				DESTINATION ".")

		if (WITH_CODEC_FFMPEG)
			install(
				FILES
					${LIBDIR}/ffmpeg/lib/libavcodec.58.18.100.dylib
					${LIBDIR}/ffmpeg/lib/libavdevice.58.3.100.dylib
					${LIBDIR}/ffmpeg/lib/libavfilter.7.16.100.dylib
					${LIBDIR}/ffmpeg/lib/libavformat.58.12.100.dylib
					${LIBDIR}/ffmpeg/lib/libavutil.56.14.100.dylib
					${LIBDIR}/ffmpeg/lib/libswscale.5.1.100.dylib
					${LIBDIR}/ffmpeg/lib/libswresample.3.1.100.dylib
					${LIBDIR}/ffmpeg/lib/libavcodec.58.dylib
					${LIBDIR}/ffmpeg/lib/libavdevice.58.dylib
					${LIBDIR}/ffmpeg/lib/libavfilter.7.dylib
					${LIBDIR}/ffmpeg/lib/libavformat.58.dylib
					${LIBDIR}/ffmpeg/lib/libavutil.56.dylib
					${LIBDIR}/ffmpeg/lib/libswscale.5.dylib
					${LIBDIR}/ffmpeg/lib/libswresample.3.dylib
					${LIBDIR}/ffmpeg/lib/libavcodec.dylib
					${LIBDIR}/ffmpeg/lib/libavdevice.dylib
					${LIBDIR}/ffmpeg/lib/libavfilter.dylib
					${LIBDIR}/ffmpeg/lib/libavformat.dylib
					${LIBDIR}/ffmpeg/lib/libavutil.dylib
					${LIBDIR}/ffmpeg/lib/libswscale.dylib
					${LIBDIR}/ffmpeg/lib/libswresample.dylib
				DESTINATION "./lib"
			)

			install(
				FILES
					${LIBDIR}/ffmpeg/lib/ffmpeg
				DESTINATION "."
				PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_EXECUTE WORLD_EXECUTE
			)

		endif()
	
	else()

		if(NOT WITH_INSTALL_PORTABLE)
			install(
				TARGETS eyesight
				DESTINATION bin
			)
		else()
			install(
				TARGETS eyesight
				DESTINATION "."
			)
		endif()
	endif()





	install(FILES  ${CMAKE_SOURCE_DIR}/release/datafiles/settings.xml
		COMPONENT Eyesight
		DESTINATION ".")

	install(FILES  ${CMAKE_SOURCE_DIR}/release/datafiles/settings_image_format.xml
		COMPONENT Eyesight
		DESTINATION ".")

	install(FILES  ${CMAKE_SOURCE_DIR}/release/datafiles/settings_movie_format.xml
		COMPONENT Eyesight
		DESTINATION ".")

	install(FILES  ${CMAKE_SOURCE_DIR}/release/datafiles/settings_camera_light.xml
		COMPONENT Eyesight
		DESTINATION ".")

	install(FILES  ${CMAKE_SOURCE_DIR}/release/datafiles/extra.khm
		COMPONENT Eyesight
		DESTINATION "./lib")

	install(DIRECTORY ${CMAKE_SOURCE_DIR}/release/datafiles/HDR
		COMPONENT Eyesight
		DESTINATION "."
		PATTERN ".git" EXCLUDE
		PATTERN ".svn" EXCLUDE)

	install(DIRECTORY ${CMAKE_SOURCE_DIR}/release/datafiles/textures
		COMPONENT Eyesight
		DESTINATION "."
		PATTERN ".git" EXCLUDE
		PATTERN ".svn" EXCLUDE)

	#install(DIRECTORY ${CMAKE_SOURCE_DIR}/release/datafiles/docs
	#	COMPONENT Eyesight
	#	DESTINATION "."
	#	PATTERN ".git" EXCLUDE
	#	PATTERN ".svn" EXCLUDE)

	#install(DIRECTORY ${CMAKE_SOURCE_DIR}/release/datafiles/examples
	#	COMPONENT Eyesight
	#	DESTINATION "."
	#	PATTERN ".git" EXCLUDE
	#	PATTERN ".svn" EXCLUDE)

	#if(UNIX AND NOT APPLE)
	#	set_target_properties(eyesight PROPERTIES INSTALL_RPATH $ORIGIN/lib)
	#endif()
	unset(SRC)
endif()

if(WIN32 AND NOT UNIX)

	if(WITH_CYCLES_STANDALONE)
		set(SRC
			eyesight_diag_cuda.cpp
			)
		add_executable(eyesight_diag_cuda ${SRC})
		cycles_target_link_libraries(eyesight_diag_cuda)

		install(TARGETS eyesight_diag_cuda
				COMPONENT Eyesight
				DESTINATION ".")

		unset(SRC)
	endif()

endif()


#{{ robobeg: 2021-08-24
#if(WITH_CYCLES_CUBIN_COMPILER)
#	# 32 bit windows is special, nvrtc is not supported on x86, so even
#	# though we are building 32 bit blender a 64 bit cubin_cc will have
#	# to be build to compile the cubins.
#	if(MSVC AND NOT CMAKE_CL_64)
#		message("Building with CUDA not supported on 32 bit, skipped")
#		set(WITH_CYCLES_CUDA_BINARIES OFF)
#	else()
#		set(SRC
#			cycles_cubin_cc.cpp
#		)
#		set(INC
#			../../../extern/cuew/include
#		)
#		add_executable(cycles_cubin_cc ${SRC})
#		include_directories(${INC})
#		target_link_libraries(cycles_cubin_cc
#			extern_cuew
#			${OPENIMAGEIO_LIBRARIES}
#			${PLATFORM_LINKLIBS}
#		)
#		#if(NOT CYCLES_STANDALONE_REPOSITORY)
#		#   target_link_libraries(cycles_cubin_cc bf_intern_guardedalloc)
#		#endif()
#		unset(SRC)
#		unset(INC)
#	endif()
#endif()
#}} robobeg: 2021-08-24

