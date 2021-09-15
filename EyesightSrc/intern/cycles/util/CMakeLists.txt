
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

#{{ robobeg : 2017-10-16

if(WITH_CYCLES_STANDALONE)
	list(APPEND INC_SYS
		${ZLIB_INCLUDE_DIRS}
	)
endif()


if(WITH_CYCLES_OPENGL)

	if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI AND WITH_ANTTWEAKBAR)
		list(APPEND INC_SYS ${ANTTWEAKBAR_INCLUDE_DIRS})
		add_definitions(-DWITH_ANTTWEAKBAR)
	endif()

endif()
#}} robobeg : 2017-10-16


#MESSAGE( STATUS "GLOG_INCLUDE_DIRS: " ${GLOG_INCLUDE_DIRS} )
#MESSAGE( STATUS "GFLAGS_INCLUDE_DIRS: " ${GFLAGS_INCLUDE_DIRS} )

#list(APPEND INC_SYS ${GLOG_INCLUDE_DIRS})
#list(APPEND INC_SYS ${GFLAGS_INCLUDE_DIRS})


set(SRC
	util_aligned_malloc.cpp
	util_debug.cpp
#{{ robobeg: 2018-04-06
	util_file_serializer.cpp
#}} robobeg: 2018-04-06
	util_guarded_allocator.cpp
#{{ robobeg: 2018-05-23
	util_image.cpp
#}} robobeg: 2018-05-23
	util_logging.cpp
	util_math_cdf.cpp
	util_md5.cpp
	util_path.cpp
	util_string.cpp
	util_simd.cpp
	util_system.cpp
	util_task.cpp
	util_thread.cpp
	util_time.cpp
	util_transform.cpp
	util_windows.cpp
#{{ robobeg: 2018-04-06
	util_xml.cpp
#}} robobeg: 2018-04-06
)

#{{ robobeg: 2017-09-14
if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI)
	list(APPEND SRC
		util_view.cpp
	)
endif()
#}} robobeg: 2017-09-14

#{{ robobeg: 2018-03-07
if(WITH_CYCLES_OPENGL)
	list(APPEND SRC
		util_opengl.cpp
	)
endif()
#}} robobeg: 2018-03-07

if(WITH_CYCLES_STANDALONE)
	list(APPEND SRC
		#util_bli_callbacks.cpp
		util_bli_dynstr.cpp
		util_bli_edgehash.cpp
		util_bli_fileops.cpp
		util_bli_fnmatch.cpp
		util_bli_gsqueue.cpp
		util_bli_jitter.cpp
		util_bli_linklist.cpp
		util_bli_listbase.cpp
		util_bli_math_base.cpp
		util_bli_math_base_inline.cpp
		util_bli_math_color.cpp
		#util_bli_math_color_inline.cpp
		util_bli_math_color_blend_inline.cpp
		util_bli_math_geom.cpp
		util_bli_math_interp.cpp
		util_bli_math_matrix.cpp
		util_bli_math_rotation.cpp
		util_bli_math_vector.cpp
		util_bli_math_vector_inline.cpp
		util_bli_memarena.cpp
		util_bli_mempool.cpp
		util_bli_path_util.cpp
		util_bli_rand.cpp
		util_bli_rect.cpp
		util_bli_string.cpp
		util_bli_string_utf8.cpp
		util_bli_system.cpp
		##util_bli_task.cpp
		##util_bli_threads.cpp
		#util_bli_utf_winfunc.cpp
		util_bli_utfconv.cpp
		util_bli_winstuff.cpp
		util_bli_winstuff_dir.cpp

	# This is odd but leave it for now...
	# Why have win32 check here? - this is only used for windows.
	# ... because one day we might want to use it on other platforms.


	)

	if(WIN32)
		list(APPEND SRC
			util_bli_utf_winfunc.cpp
		)
	endif()

endif()

set(SRC_HEADERS
	util_algorithm.h
	util_aligned_malloc.h
	util_args.h
	util_atomic.h
	util_boundbox.h
#{{ robobeg: 2018-04-20
    util_color.h
#}}robobeg: 2018-04-20
	util_debug.h
	util_defines.h
#{{ robobeg: 2018-04-06
	util_file_serializer.h
#}} robobeg: 2018-04-06
	util_foreach.h
	util_function.h
	util_guarded_allocator.h
	util_half.h
	util_hash.h
	util_image.h
	util_image_impl.h
	util_list.h
	util_logging.h
	util_map.h
	util_math.h
	util_math_cdf.h
	util_math_fast.h
	util_math_intersect.h
	util_math_float2.h
	util_math_float3.h
	util_math_float4.h
	util_math_int2.h
	util_math_int3.h
	util_math_int4.h
	util_math_matrix.h
	util_md5.h
#{{ robobeg: 2018-03-07
	#util_opengl.h
#}} robobeg: 2018-03-07
	util_optimization.h
	util_param.h
	util_path.h
	util_progress.h
	util_projection.h
	util_queue.h
	util_rect.h
	util_set.h
	util_simd.h
	util_sky_model.cpp
	util_sky_model.h
	util_sky_model_data.h
	util_avxf.h
	util_sseb.h
	util_ssef.h
	util_ssei.h
	util_stack_allocator.h
	util_static_assert.h
	util_stats.h
	util_string.h
	util_system.h
	util_task.h
	util_texture.h
	util_thread.h
	util_time.h
	util_transform.h
	util_types.h
	util_types_float2.h
	util_types_float2_impl.h
	util_types_float3.h
	util_types_float3_impl.h
	util_types_float4.h
	util_types_float4_impl.h
	util_types_int2.h
	util_types_int2_impl.h
	util_types_int3.h
	util_types_int3_impl.h
	util_types_int4.h
	util_types_int4_impl.h
	util_types_uchar2.h
	util_types_uchar2_impl.h
	util_types_uchar3.h
	util_types_uchar3_impl.h
	util_types_uchar4.h
	util_types_uchar4_impl.h
	util_types_uint2.h
	util_types_uint2_impl.h
	util_types_uint3.h
	util_types_uint3_impl.h
	util_types_uint4.h
	util_types_uint4_impl.h
	util_types_ushort4.h
	util_types_vector3.h
	util_types_vector3_impl.h
	util_vector.h
	util_version.h
#{{ robobeg: 2017-09-14
	#util_view.h
#}} robobeg: 2017-09-14
	util_windows.h
	util_xml.h
)

#{{ robobeg: 2017-09-14
if(WITH_CYCLES_STANDALONE AND WITH_CYCLES_STANDALONE_GUI)
	list(APPEND SRC_HEADERS
		util_view.h
	)
endif()
#}} robobeg: 2017-09-14

#{{ robobeg: 2018-03-07
if(WITH_CYCLES_OPENGL)
	list(APPEND SRC_HEADERS
		util_opengl.h
	)
endif()
#}} robobeg: 2018-03-07

if(WITH_CYCLES_STANDALONE)
	list(APPEND SRC_HEADERS
		util_bli_alloca.h
		#util_bli_callbacks.h
		util_bli_color_types.h
		util_bli_compiler_attrs.h
		util_bli_compiler_compat.h
		util_bli_compiler_typecheck.h
		util_bli_dynstr.h
		util_bli_edgehash.h
		util_bli_fileops.h
		util_bli_fileops_types.h
		util_bli_fnmatch.h
		util_bli_gsqueue.h
		util_bli_jitter.h
		util_bli_linklist.h
		util_bli_listbase.h
		util_bli_list_sort_impl.h
		util_bli_math_base.h
		util_bli_math_color.h
		util_bli_math_color_blend.h
		util_bli_math_geom.h
		util_bli_math_inline.h
		util_bli_math_interp.h
		util_bli_math_matrix.h
		util_bli_math_rotation.h
		util_bli_math_vector.h
		util_bli_memarena.h
		util_bli_mempool.h
		util_bli_path_util.h
		util_bli_rand.h
		util_bli_rect.h
		util_bli_strict_flags.h
		util_bli_string.h
		util_bli_string_utf8.h
		util_bli_sys_types.h
		util_bli_system.h
		##util_bli_task.h
		##util_bli_threads.h
		util_bli_utfconv.h
		util_bli_utildefines.h
		util_bli_vec_types.h
		util_bli_winstuff.h
	)

	# This is odd but leave it for now...
	# Why have win32 check here? - this is only used for windows.
	# ... because one day we might want to use it on other platforms.
	if(WIN32)
		list(APPEND SRC_HEADERS
			util_bli_utf_winfunc.h
		)
	endif()

endif()



include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

add_definitions(${GL_DEFINITIONS})

cycles_add_library(cycles_util ${SRC} ${SRC_HEADERS})
