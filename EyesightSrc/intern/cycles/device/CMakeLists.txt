
set(INC
	..
	../../glew-mx
)

#{{ robobeg: 2018-03-06
#set(INC_SYS
#	${GLEW_INCLUDE_DIR}
#	../../../extern/clew/include
#)
set(INC_SYS
	../../../extern/clew/include
)

if(WITH_CYCLES_OPENGL)
	list(APPEND INC_SYS
		${GLEW_INCLUDE_DIR}
	)
endif()

#}} robobeg: 2018-03-06



set(SRC
	device.cpp
	device_cpu.cpp
	device_cuda.cpp
	device_denoising.cpp
	device_memory.cpp
	device_multi.cpp
	device_opencl.cpp
	device_split_kernel.cpp
	device_task.cpp
)

set(SRC_OPENCL
	opencl/opencl.h
	opencl/memory_manager.h
	opencl/opencl_base.cpp
	opencl/opencl_mega.cpp
	opencl/opencl_split.cpp
	opencl/opencl_util.cpp
	opencl/memory_manager.cpp
)

#if(WITH_CYCLES_NETWORK)
#	list(APPEND SRC
#		device_network.cpp
#	)
#endif()

set(SRC_HEADERS
	device.h
	device_denoising.h
	device_memory.h
	device_intern.h
	device_network.h
	device_split_kernel.h
	device_task.h
)

add_definitions(${GL_DEFINITIONS})


#{{ robobeg: 2018-03-06
if(WITH_CYCLES_DEVICE_CUDA)
#}} robobeg: 2018-03-06
	add_definitions(-DWITH_CYCLES_DEVICE_CUDA)
	if(WITH_CUDA_DYNLOAD)
		list(APPEND INC
			../../../extern/cuew/include
		)
		add_definitions(-DWITH_CUDA_DYNLOAD)
	else()
		list(APPEND INC_SYS
			${CUDA_TOOLKIT_INCLUDE}
		)
		add_definitions(-DCYCLES_CUDA_NVCC_EXECUTABLE="${CUDA_NVCC_EXECUTABLE}")
	endif()

#{{ robobeg : 2018-07-02, CUDA TOOLKIT ADDITIONAL VERSIONS


	if(WITH_CYCLES_CUDA_BINARIES)

		# CUDA version
		execute_process(COMMAND ${CUDA_NVCC_EXECUTABLE} "--version" OUTPUT_VARIABLE NVCC_OUT)
		string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\1" CUDA_VERSION_MAJOR "${NVCC_OUT}")
		string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\2" CUDA_VERSION_MINOR "${NVCC_OUT}")
		set(LOCAL_CUDA_VERSION "${CUDA_VERSION_MAJOR}${CUDA_VERSION_MINOR}")

		set(CUDA_SUPPORT_ARCH_LIST)



		macro(CYCLES_SUPPORT_ARCH_LIST_ADD arch)
			list(APPEND CUDA_SUPPORT_ARCH_LIST ${arch}_${LOCAL_CUDA_VERSION})
		endmacro()

		foreach(arch ${CYCLES_CUDA_BINARIES_ARCH})
			CYCLES_SUPPORT_ARCH_LIST_ADD(${arch})
		endforeach()


		if (WITH_CUDA_DYNLOAD)

			if (CUDA_NVCC_EXECUTABLE2)
				execute_process(COMMAND ${CUDA_NVCC_EXECUTABLE2} "--version" OUTPUT_VARIABLE NVCC_OUT2)
				string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\1" CUDA_VERSION_MAJOR2 "${NVCC_OUT2}")
				string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\2" CUDA_VERSION_MINOR2 "${NVCC_OUT2}")
				set(LOCAL_CUDA_VERSION2 "${CUDA_VERSION_MAJOR2}${CUDA_VERSION_MINOR2}")

				if ( CYCLES_CUDA_BINARIES_ARCH2 )

					macro(CYCLES_SUPPORT_ARCH_LIST_ADD2 arch)
						list(APPEND CUDA_SUPPORT_ARCH_LIST ${arch}_${LOCAL_CUDA_VERSION2})
					endmacro()

					foreach(arch ${CYCLES_CUDA_BINARIES_ARCH2})
						CYCLES_SUPPORT_ARCH_LIST_ADD2(${arch})
					endforeach()

				endif()

			endif()

			if (CUDA_NVCC_EXECUTABLE3)
				execute_process(COMMAND ${CUDA_NVCC_EXECUTABLE3} "--version" OUTPUT_VARIABLE NVCC_OUT3)
				string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\1" CUDA_VERSION_MAJOR3 "${NVCC_OUT3}")
				string(REGEX REPLACE ".*release ([0-9]+)\\.([0-9]+).*" "\\2" CUDA_VERSION_MINOR3 "${NVCC_OUT3}")
				set(LOCAL_CUDA_VERSION3 "${CUDA_VERSION_MAJOR3}${CUDA_VERSION_MINOR3}")

				if ( CYCLES_CUDA_BINARIES_ARCH3 )

					macro(CYCLES_SUPPORT_ARCH_LIST_ADD3 arch)
						list(APPEND CUDA_SUPPORT_ARCH_LIST ${arch}_${LOCAL_CUDA_VERSION3})
					endmacro()

					foreach(arch ${CYCLES_CUDA_BINARIES_ARCH3})
						CYCLES_SUPPORT_ARCH_LIST_ADD3(${arch})
					endforeach()

				endif()

			endif()
		endif()

		string(REPLACE ";" "." CUDA_SUPPORT_ARCH_LIST_DOT "${CUDA_SUPPORT_ARCH_LIST}")

		add_definitions("-DCUDA_SUPPORT_ARCH_LIST=${CUDA_SUPPORT_ARCH_LIST_DOT}")

	endif()
#}} robobeg : 2018-07-02, CUDA TOOLKIT ADDITIONAL VERSIONS


#{{ robobeg: 2018-03-06
endif()
#}} robobeg: 2018-03-06
#{{ robobeg: 2018-04-11
if (WITH_CYCLES_DEVICE_OPENCL)
	add_definitions(-DWITH_CYCLES_DEVICE_OPENCL)
endif()
#}} robobeg: 2018-04-11


#if(WITH_CYCLES_NETWORK)
#	add_definitions(-DWITH_NETWORK)
#endif()
#{{ robobeg: 2018-04-11
#if(WITH_CYCLES_DEVICE_OPENCL)
#	add_definitions(-DWITH_CYCLES_DEVICE_OPENCL)
#endif()
#}} robobeg: 2018-04-11
#{{ robobeg: 2018-03-06
#if(WITH_CYCLES_DEVICE_CUDA)
#	add_definitions(-DWITH_CYCLES_DEVICE_CUDA)
#endif()
#}} robobeg: 2018-03-06
if(WITH_CYCLES_DEVICE_MULTI)
	add_definitions(-DWITH_MULTI)
endif()

include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

cycles_add_library(cycles_device ${SRC} ${SRC_OPENCL} ${SRC_HEADERS})
