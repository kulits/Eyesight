set(INC 
	..
)

set(INC_SYS
	${JPEG_INCLUDE_DIR}
)

set(SRC
	movie_writeavi.cpp
	movie_format.cpp
	image_format.cpp
)

set(SRC_HEADERS
	movie_writeavi.h
	movie_format.h
	image_format.h
)

#if(WITH_CODEC_AVI)
#	list(APPEND SRC
#		movie_avi.cpp
#		movie_avi_codecs.cpp
#		movie_avi_endian.cpp
#		movie_avi_mjpeg.cpp
#		movie_avi_options.cpp
#		movie_avi_rgb.cpp
#		movie_avi_rgb32.cpp		
#	)
#
#	list(APPEND SRC_HEADERS
#		movie_avi.h
#		movie_avi_endian.h
#		movie_avi_intern.h
#		movie_avi_mjpeg.h
#		movie_avi_rgb.h
#		movie_avi_rgb32.h
#	)
#
#	add_definitions(-DWITH_AVI)
#endif()

list(APPEND INC_SYS
	${FFMPEG_INCLUDE_DIRS}
)

if(WITH_CODEC_FFMPEG)
	list(APPEND INC
		../../ffmpeg
	)

	list(APPEND SRC
		movie_writeffmpeg.cpp
	)
	list(APPEND SRC_HEADERS
		movie_writeffmpeg.h
	)
	add_definitions(-DWITH_FFMPEG)
endif()

#if(WITH_CODEC_QUICKTIME)
#	list(APPEND INC_SYS
#		${QUICKTIME_INCLUDE_DIRS}
#	)	
#	list(APPEND SRC
#		movie_qtkit.export.m
#	)
#	list(APPEND SRC_HEADERS
#		movie_quicktime_export.h
#	)
#	add_definitions(-DWITH_QUICKTIME)
#
#endif()

if(WITH_CODEC_GIF)
	list(APPEND INC_SYS
		${GIFLIB_INCLUDE_DIRS}
	)
	list(APPEND SRC
		movie_writegif.cpp
	)
	list(APPEND SRC_HEADERS
		movie_writegif.h
	)
	add_definitions(-DWITH_GIF)
endif()


#if(WITH_IMAGE_FRAMESERVER)
#	list(APPEND SRC
#		movie_writeframeserver.cpp
#	)
#	list(APPEND SRC_HEADERS
#		movie_writeframeserver.h	
#	)
#	add_definitions(-DWITH_FRAMESERVER)
#endif()

include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})


cycles_add_library(cycles_movie ${SRC} ${SRC_HEADERS})

