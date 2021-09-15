
set(INC
	..
	../../glew-mx
)

#{{ robobeg: 2018-03-06
#set(INC_SYS
#	${GLEW_INCLUDE_DIR}
#)
set(INC_SYS
)

if(WITH_CYCLES_OPENGL)
	list(APPEND INC_SYS
		${GLEW_INCLUDE_DIR}
	)
endif()

#}} robobeg: 2018-03-06



set(SRC
#{{ robobeg: 201805-03
    anientity.cpp
    animation.cpp
	anitransform.cpp
#}} robobeg: 201805-03
	attribute.cpp
	background.cpp
#{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	#bake.cpp
#}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	buffers.cpp
	camera.cpp
	constant_fold.cpp
	film.cpp
	graph.cpp
	image.cpp
	integrator.cpp
#{{ robobeg: 201805-03
    joint.cpp
#}} robobeg: 201805-03
	light.cpp
	mesh.cpp
	mesh_displace.cpp
	mesh_subdivision.cpp
	mesh_volume.cpp
	nodes.cpp
	object.cpp
#{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	#osl.cpp
#}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	particles.cpp
	curves.cpp
	scene.cpp
	session.cpp
	shader.cpp
	sobol.cpp
	svm.cpp
	tables.cpp
	tile.cpp
)

set(SRC_HEADERS
#{{ robobeg: 201805-03
    anientity.h
    animation.h
	anitransform.h
#}} robobeg: 201805-03
	attribute.h
#{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	#bake.h
#}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	background.h
	buffers.h
	camera.h
	constant_fold.h
	film.h
	graph.h
	image.h
	integrator.h
#{{ robobeg: 2018-05-03
    joint.h
#}} robobeg: 2018-05-03
	light.h
	mesh.h
	nodes.h
	object.h
#{{ robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	#osl.h
#}} robobeg: 2018-01-19, SHADER_SIMPLIFICATION
	particles.h
	curves.h
	scene.h
	session.h
	shader.h
	sobol.h
	svm.h
	tables.h
	tile.h
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${RTTI_DISABLE_FLAGS}")

include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

add_definitions(${GL_DEFINITIONS})

cycles_add_library(cycles_render ${SRC} ${SRC_HEADERS})
