set(INC
	..
)

set(INC_SYS
	../../../extern/clew/include
)

set(SRC
	##postprocess_compositor.h
	postprocess_defines.h

	##postprocess_compositor.cpp
	postprocess_postprocess.cpp
	postprocess_postprocess.h
	postprocess_nodeconverter.cpp
	postprocess_nodeconverter.h
	postprocess_nodeoperationbuilder.cpp
	postprocess_nodeoperationbuilder.h
	postprocess_nodegraph.cpp
	postprocess_nodegraph.h
	postprocess_converter.cpp
	postprocess_converter.h
	postprocess_executiongroup.cpp
	postprocess_executiongroup.h
	postprocess_image.h
	postprocess_image.cpp
	postprocess_node.cpp
	postprocess_node.h
	postprocess_nodeoperation.cpp
	postprocess_nodeoperation.h
	postprocess_socketreader.cpp
	postprocess_socketreader.h
	postprocess_memoryproxy.cpp
	postprocess_memoryproxy.h
	postprocess_memorybuffer.cpp
	postprocess_memorybuffer.h
	##postprocess_workscheduler.cpp
	##postprocess_workscheduler.h
	##postprocess_workpackage.cpp
	##postprocess_workpackage.h
	postprocess_chunkorder.cpp
	postprocess_chunkorder.h
	postprocess_chunkorderhotspot.cpp
	postprocess_chunkorderhotspot.h
	##postprocess_device.cpp
	##postprocess_device.h
	##postprocess_cpudevice.cpp
	##postprocess_cpudevice.h
	##postprocess_opencldevice.cpp
	##postprocess_opencldevice.h
	postprocess_compositorcontext.cpp
	postprocess_compositorcontext.h
	postprocess_singlethreadedoperation.cpp
	postprocess_singlethreadedoperation.h
	postprocess_debug.cpp
	postprocess_debug.h

	postprocess_qualitystephelper.h
	postprocess_qualitystephelper.cpp

	# internal nodes
	postprocess_socketproxynode.cpp
	postprocess_socketproxynode.h

	# input nodes
	postprocess_renderlayersnode.cpp
	postprocess_renderlayersnode.h
	postprocess_imagenode.cpp
	postprocess_imagenode.h
	#postprocess_texturenode.cpp
	#postprocess_texturenode.h
	postprocess_bokehimagenode.cpp
	postprocess_bokehimagenode.h
	postprocess_colornode.cpp
	postprocess_colornode.h
	postprocess_valuenode.cpp
	postprocess_valuenode.h
	postprocess_vectornode.cpp
	postprocess_vectornode.h
	postprocess_timenode.cpp
	postprocess_timenode.h
	postprocess_switchnode.cpp
	postprocess_switchnode.h
	#postprocess_switchviewnode.cpp
	#postprocess_switchviewnode.h
	#postprocess_movieclipnode.cpp
	#postprocess_movieclipnode.h
	postprocess_outputfilenode.cpp
	postprocess_outputfilenode.h
	#postprocess_masknode.cpp
	#postprocess_masknode.h

	# output nodes
	postprocess_compositornode.cpp
	postprocess_compositornode.h
#{{ robobeg : 2017-10-27
	postprocess_viewernode.cpp
	postprocess_viewernode.h
	postprocess_splitviewernode.cpp
	postprocess_splitviewernode.h
#}} robobeg : 2017-10-27
	postprocess_viewlevelsnode.cpp
	postprocess_viewlevelsnode.h
	postprocess_calculatestandarddeviationoperation.cpp
	postprocess_calculatestandarddeviationoperation.h
	postprocess_calculatemeanoperation.cpp
	postprocess_calculatemeanoperation.h

	# distort nodes
	postprocess_translatenode.cpp
	postprocess_translatenode.h
	postprocess_scalenode.cpp
	postprocess_scalenode.h
	postprocess_rotatenode.cpp
	postprocess_rotatenode.h
	postprocess_flipnode.cpp
	postprocess_flipnode.h

	postprocess_mapuvnode.cpp
	postprocess_mapuvnode.h
	postprocess_displacenode.cpp
	postprocess_displacenode.h

	postprocess_differencemattenode.cpp
	postprocess_differencemattenode.h
	postprocess_luminancemattenode.cpp
	postprocess_luminancemattenode.h
	postprocess_distancemattenode.cpp
	postprocess_distancemattenode.h
	postprocess_chromamattenode.cpp
	postprocess_chromamattenode.h
	postprocess_colormattenode.cpp
	postprocess_colormattenode.h
	postprocess_channelmattenode.cpp
	postprocess_channelmattenode.h
	postprocess_lensdistortionnode.cpp
	postprocess_lensdistortionnode.h

	postprocess_glarenode.cpp
	postprocess_glarenode.h

	postprocess_sunbeamsnode.cpp
	postprocess_sunbeamsnode.h
	postprocess_sunbeamsoperation.cpp
	postprocess_sunbeamsoperation.h

	#postprocess_cornerpinnode.cpp
	#postprocess_cornerpinnode.h
	#postprocess_planetrackdeformnode.cpp
	#postprocess_planetrackdeformnode.h

	postprocess_cropnode.cpp
	postprocess_cropnode.h
	postprocess_cropoperation.cpp
	postprocess_cropoperation.h

	postprocess_transformnode.cpp
	postprocess_transformnode.h
	#postprocess_stabilize2dnode.cpp
	#postprocess_stabilize2dnode.h
	#postprocess_moviedistortionnode.cpp
	#postprocess_moviedistortionnode.h
	postprocess_defocusnode.cpp
	postprocess_defocusnode.h

	# color nodes
	#postprocess_vectorcurvenode.cpp
	#postprocess_vectorcurvenode.h
	postprocess_colorcurvenode.cpp
	postprocess_colorcurvenode.h
	postprocess_colortobwnode.cpp
	postprocess_colortobwnode.h
	postprocess_colorrampnode.cpp
	postprocess_colorrampnode.h
	postprocess_mixnode.cpp
	postprocess_mixnode.h
	postprocess_alphaovernode.cpp
	postprocess_alphaovernode.h
	postprocess_zcombinenode.cpp
	postprocess_zcombinenode.h
	postprocess_brightnessnode.cpp
	postprocess_brightnessnode.h
	postprocess_colorbalancenode.cpp
	postprocess_colorbalancenode.h
	postprocess_invertnode.cpp
	postprocess_invertnode.h
	postprocess_gammanode.cpp
	postprocess_gammanode.h
	postprocess_setalphanode.cpp
	postprocess_setalphanode.h
	postprocess_convertalphanode.cpp
	postprocess_convertalphanode.h
	postprocess_huesaturationvaluenode.cpp
	postprocess_huesaturationvaluenode.h
	#postprocess_huesaturationvaluecorrectnode.cpp
	#postprocess_huesaturationvaluecorrectnode.h
	postprocess_colorcorrectionnode.cpp
	postprocess_colorcorrectionnode.h
	postprocess_tonemapnode.cpp
	postprocess_tonemapnode.h
	postprocess_tonemapoperation.cpp
	postprocess_tonemapoperation.h

	# converter nodes
	postprocess_idmasknode.cpp
	postprocess_idmasknode.h
	postprocess_separatecolornode.cpp
	postprocess_separatecolornode.h
	postprocess_combinecolornode.cpp
	postprocess_combinecolornode.h

	postprocess_normalnode.cpp
	postprocess_normalnode.h
	postprocess_normalizenode.cpp
	postprocess_normalizenode.h
	postprocess_mathnode.cpp
	postprocess_mathnode.h
	postprocess_mapvaluenode.cpp
	postprocess_mapvaluenode.h
	postprocess_maprangenode.cpp
	postprocess_maprangenode.h

	postprocess_normalizeoperation.cpp
	postprocess_normalizeoperation.h

	postprocess_pixelatenode.cpp
	postprocess_pixelatenode.h
	postprocess_pixelateoperation.cpp
	postprocess_pixelateoperation.h

	# filter nodes
	postprocess_bilateralblurnode.cpp
	postprocess_bilateralblurnode.h
	postprocess_bilateralbluroperation.cpp
	postprocess_bilateralbluroperation.h
	postprocess_vectorblurnode.cpp
	postprocess_vectorblurnode.h
	postprocess_vectorbluroperation.cpp
	postprocess_vectorbluroperation.h

	postprocess_filternode.cpp
	postprocess_filternode.h
	postprocess_despecklenode.cpp
	postprocess_despecklenode.h
	postprocess_dilateerodenode.cpp
	postprocess_dilateerodenode.h
	postprocess_inpaintnode.cpp
	postprocess_inpaintnode.h
	postprocess_blurnode.cpp
	postprocess_blurnode.h
	postprocess_bokehblurnode.cpp
	postprocess_bokehblurnode.h
	postprocess_directionalblurnode.cpp
	postprocess_directionalblurnode.h
	postprocess_gaussianalphaxbluroperation.cpp
	postprocess_gaussianalphaxbluroperation.h
	postprocess_gaussianalphaybluroperation.cpp
	postprocess_gaussianalphaybluroperation.h
	postprocess_gaussianxbluroperation.cpp
	postprocess_gaussianxbluroperation.h
	postprocess_gaussianybluroperation.cpp
	postprocess_gaussianybluroperation.h
	postprocess_gaussianbokehbluroperation.cpp
	postprocess_gaussianbokehbluroperation.h
	postprocess_bokehbluroperation.cpp
	postprocess_bokehbluroperation.h
	postprocess_variablesizebokehbluroperation.cpp
	postprocess_variablesizebokehbluroperation.h
	postprocess_fastgaussianbluroperation.cpp
	postprocess_fastgaussianbluroperation.h
	postprocess_blurbaseoperation.cpp
	postprocess_blurbaseoperation.h
	postprocess_directionalbluroperation.cpp
	postprocess_directionalbluroperation.h
	#postprocess_movieclipattributeoperation.cpp
	#postprocess_movieclipattributeoperation.h
	#postprocess_moviedistortionoperation.cpp
	#postprocess_moviedistortionoperation.h
	postprocess_gammacorrectoperation.h
	postprocess_gammacorrectoperation.cpp

	# matte nodes
	postprocess_boxmasknode.cpp
	postprocess_boxmasknode.h
	postprocess_ellipsemasknode.cpp
	postprocess_ellipsemasknode.h
	postprocess_colorspillnode.cpp
	postprocess_colorspillnode.h
	postprocess_doubleedgemasknode.cpp
	postprocess_doubleedgemasknode.h

	postprocess_doubleedgemaskoperation.cpp
	postprocess_doubleedgemaskoperation.h


	#postprocess_keyingscreennode.cpp
	#postprocess_keyingscreennode.h
	#postprocess_keyingscreenoperation.cpp
	#postprocess_keyingscreenoperation.h

	#postprocess_trackpositionnode.cpp
	#postprocess_trackpositionnode.h
	#postprocess_trackpositionoperation.cpp
	#postprocess_trackpositionoperation.h

	#postprocess_keyingnode.cpp
	#postprocess_keyingnode.h
	#postprocess_keyingoperation.cpp
	#postprocess_keyingoperation.h
	#postprocess_keyingbluroperation.cpp
	#postprocess_keyingbluroperation.h
	#postprocess_keyingdespilloperation.cpp
	#postprocess_keyingdespilloperation.h
	#postprocess_keyingclipoperation.cpp
	#postprocess_keyingclipoperation.h
	
	postprocess_colorspilloperation.cpp
	postprocess_colorspilloperation.h
	postprocess_renderlayersprog.cpp
	postprocess_renderlayersprog.h

	postprocess_imageoperation.cpp
	postprocess_imageoperation.h
	#postprocess_multilayerimageoperation.cpp
	#postprocess_multilayerimageoperation.h
	#postprocess_textureoperation.cpp
	#postprocess_textureoperation.h
	postprocess_bokehimageoperation.cpp
	postprocess_bokehimageoperation.h


	postprocess_socketproxyoperation.h
	postprocess_socketproxyoperation.cpp

	postprocess_compositoroperation.h
	postprocess_compositoroperation.cpp
	##postprocess_outputfileoperation.h
	##postprocess_outputfileoperation.cpp
	##postprocess_outputfilemultiviewoperation.h
	##postprocess_outputfilemultiviewoperation.cpp
#{{ robobeg: 2017-10-27
	##postprocess_vieweroperation.h
	##postprocess_vieweroperation.cpp
	##postprocess_previewoperation.h
	##postprocess_previewoperation.cpp
#}} robobeg: 2017-10-27
	#postprocess_splitoperation.h
	#postprocess_splitoperation.cpp
	postprocess_convertdepthtoradiusoperation.h
	postprocess_convertdepthtoradiusoperation.cpp
	postprocess_zcombineoperation.cpp
	postprocess_zcombineoperation.h

	postprocess_changehsvoperation.h
	postprocess_changehsvoperation.cpp
	postprocess_colorcurveoperation.h
	postprocess_colorcurveoperation.cpp
	postprocess_colorrampoperation.h
	postprocess_colorrampoperation.cpp
	#postprocess_vectorcurveoperation.h
	#postprocess_vectorcurveoperation.cpp
	postprocess_curvebaseoperation.h
	postprocess_curvebaseoperation.cpp
	#postprocess_huesaturationvaluecorrectoperation.cpp
	#postprocess_huesaturationvaluecorrectoperation.h
	postprocess_differencematteoperation.cpp
	postprocess_differencematteoperation.h
	postprocess_luminancematteoperation.cpp
	postprocess_luminancematteoperation.h
	postprocess_distancergbmatteoperation.cpp
	postprocess_distancergbmatteoperation.h
	postprocess_distanceyccmatteoperation.cpp
	postprocess_distanceyccmatteoperation.h
	postprocess_chromamatteoperation.cpp
	postprocess_chromamatteoperation.h
	postprocess_colormatteoperation.cpp
	postprocess_colormatteoperation.h
	postprocess_channelmatteoperation.cpp
	postprocess_channelmatteoperation.h

	postprocess_readbufferoperation.cpp
	postprocess_readbufferoperation.h
	postprocess_writebufferoperation.cpp
	postprocess_writebufferoperation.h
	postprocess_mixoperation.h
	postprocess_mixoperation.cpp
	postprocess_brightnessoperation.cpp
	postprocess_brightnessoperation.h
	postprocess_gammaoperation.cpp
	postprocess_gammaoperation.h
	postprocess_colorcorrectionoperation.cpp
	postprocess_colorcorrectionoperation.h
	postprocess_setvalueoperation.h
	postprocess_setvalueoperation.cpp
	postprocess_setcoloroperation.h
	postprocess_setcoloroperation.cpp
	postprocess_setvectoroperation.h
	postprocess_setvectoroperation.cpp

	postprocess_mathbaseoperation.h
	postprocess_mathbaseoperation.cpp

	postprocess_alphaovermixedoperation.h
	postprocess_alphaovermixedoperation.cpp
	postprocess_alphaoverpremultiplyoperation.h
	postprocess_alphaoverpremultiplyoperation.cpp
	postprocess_alphaoverkeyoperation.h
	postprocess_alphaoverkeyoperation.cpp

	postprocess_colorbalancelggoperation.h
	postprocess_colorbalancelggoperation.cpp
	postprocess_colorbalanceasccdloperation.h
	postprocess_colorbalanceasccdloperation.cpp
	postprocess_invertoperation.cpp
	postprocess_invertoperation.h
	postprocess_setalphaoperation.cpp
	postprocess_setalphaoperation.h
	postprocess_mapvalueoperation.cpp
	postprocess_mapvalueoperation.h
	postprocess_maprangeoperation.cpp
	postprocess_maprangeoperation.h

	# distort operation
	postprocess_translateoperation.h
	postprocess_translateoperation.cpp
	postprocess_wrapoperation.h
	postprocess_wrapoperation.cpp
	postprocess_rotateoperation.h
	postprocess_rotateoperation.cpp
	postprocess_scaleoperation.h
	postprocess_scaleoperation.cpp
	postprocess_mapuvoperation.h
	postprocess_mapuvoperation.cpp
	postprocess_displaceoperation.h
	postprocess_displaceoperation.cpp
	postprocess_displacesimpleoperation.h
	postprocess_displacesimpleoperation.cpp
	postprocess_flipoperation.h
	postprocess_flipoperation.cpp
	postprocess_projectorlensdistortionoperation.cpp
	postprocess_projectorlensdistortionoperation.h
	postprocess_screenlensdistortionoperation.cpp
	postprocess_screenlensdistortionoperation.h
	#postprocess_planedistortcommonoperation.cpp
	#postprocess_planedistortcommonoperation.h
	#postprocess_planetrackoperation.cpp
	#postprocess_planetrackoperation.h
	#postprocess_planecornerpinoperation.cpp
	#postprocess_planecornerpinoperation.h

	#filter operations
	postprocess_convolutionfilteroperation.h
	postprocess_convolutionfilteroperation.cpp
	postprocess_convolutionedgefilteroperation.h
	postprocess_convolutionedgefilteroperation.cpp
	postprocess_despeckleoperation.cpp
	postprocess_despeckleoperation.h
	postprocess_dilateerodeoperation.cpp
	postprocess_dilateerodeoperation.h
	postprocess_inpaintoperation.cpp
	postprocess_inpaintoperation.h
	postprocess_glarethresholdoperation.cpp
	postprocess_glarethresholdoperation.h
	postprocess_glarebaseoperation.cpp
	postprocess_glarebaseoperation.h
	postprocess_glaresimplestaroperation.cpp
	postprocess_glaresimplestaroperation.h
	postprocess_glarestreaksoperation.cpp
	postprocess_glarestreaksoperation.h
	postprocess_glareghostoperation.cpp
	postprocess_glareghostoperation.h
	postprocess_glarefogglowoperation.cpp
	postprocess_glarefogglowoperation.h
	postprocess_setsampleroperation.cpp
	postprocess_setsampleroperation.h


	#convert operations
	postprocess_idmaskoperation.cpp
	postprocess_idmaskoperation.h
	postprocess_convertoperation.cpp
	postprocess_convertoperation.h

	postprocess_dotproductoperation.cpp
	postprocess_dotproductoperation.h

	# matte operation
	postprocess_boxmaskoperation.h
	postprocess_boxmaskoperation.cpp
	postprocess_ellipsemaskoperation.h
	postprocess_ellipsemaskoperation.cpp

	#postprocess_movieclipoperation.cpp
	#postprocess_movieclipoperation.h
	#postprocess_convertcolorprofileoperation.cpp
	#postprocess_convertcolorprofileoperation.h

	postprocess_antialiasoperation.cpp
	postprocess_antialiasoperation.h

	#postprocess_maskoperation.cpp
	#postprocess_maskoperation.h
)

include_directories(${INC})
include_directories(SYSTEM ${INC_SYS})

#data_to_c(${CMAKE_CURRENT_SOURCE_DIR}/postprocess_openclkernels.cl
#          ${CMAKE_CURRENT_BINARY_DIR}/postprocess_openclkernels.cl.h SRC)

add_definitions(-DCL_USE_DEPRECATED_OPENCL_1_1_APIS)

cycles_add_library(cycles_postprocess ${SRC})
