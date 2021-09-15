remove_strict_flags()

set(INC
	..
)

set(INC_SYS
	${OPENCOLLADA_INCLUDE_DIRS}
)

set(SRC
	collada_DocumentImporter.cpp
	collada_ErrorHandler.cpp
	collada_ImportSettings.cpp
	collada_ExtraHandler.cpp
	collada_ExtraTags.cpp
	#collada_MeshImporter.cpp
	collada_TransformReader.cpp
	collada_internal.cpp
	collada_utils.cpp

	collada_DocumentImporter.h
	collada_ErrorHandler.h
	collada_ImportSettings.h
	collada_ExtraHandler.h
	collada_ExtraTags.h
	#collada_MeshImporter.h
	#collada_TransformReader.h
	collada_internal.h
	collada_utils.h
)
include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

if(CMAKE_COMPILER_IS_GNUCXX)
	# COLLADAFWArray.h gives error with gcc 4.5
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fpermissive")
endif()

cycles_add_library(cycles_collada ${SRC})
