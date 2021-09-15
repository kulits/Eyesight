


#ifndef _POSTPROCESS_RenderLayersBaseProg_h
#define _POSTPROCESS_RenderLayersBaseProg_h

#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_scene_types.h"
//#include "BLI_listbase.h"
#include "util/util_bli_listbase.h"
//#include "BKE_image.h"

//extern "C" {
//#  include "RE_pipeline.h"
//#  include "RE_shader_ext.h"
//#  include "RE_render_ext.h"
////#  include "MEM_guardedalloc.h"
//}

CCL_NAMESPACE_BEGIN


/**
 * Base class for all renderlayeroperations
 *
 * @todo: rename to operation.
 */

class RenderLayersProg : public NodeOperation 
{
protected:
	/**
	 * Reference to the scene object.
	 */
//{{ robobeg : 2017-10-30
	//Scene *m_scene;
//}} robobeg : 2017-10-30
	
	/**
	 * layerId of the layer where this operation needs to get its data from
	 */
	short m_layerId;

	/**
	 * viewName of the view to use (unless another view is specified by the node
	 */
	const char *m_viewName;

	/**
	 * cached instance to the float buffer inside the layer
	 */
	const float *m_inputBuffer;
	
	/**
	 * renderpass where this operation needs to get its data from
	 */
	std::string m_passName;
	
	int m_elementsize;

	/**
	 * @brief render data used for active rendering
	 */
//{{ robobeg : 2017-10-30
	//const RenderData *m_rd;
//}} robobeg : 2017-10-30
	
	/**
	 * Determine the output resolution. The resolution is retrieved from the Renderer
	 */
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	
	/**
	 * retrieve the reference to the float buffer of the renderer.
	 */
	inline const float *getInputBuffer() { return this->m_inputBuffer; }

	void doInterpolation(float output[4], float x, float y, PixelSampler sampler);
public:
	/**
	 * Constructor
	 */
	RenderLayersProg(const char *passName, SocketDataCategory type, int elementsize);
	/**
	 * setter for the scene field. Will be called from
	 * @see RenderLayerNode to set the actual scene where
	 * the data will be retrieved from.
	 */
//{{ robobeg : 2017-10-30
	//void setScene(Scene *scene) { this->m_scene = scene; }
	//Scene *getScene() { return this->m_scene; }

	//void setRenderData(const RenderData *rd) { this->m_rd = rd; }
//}} robobeg: 2017-10-30
	void setLayerId(short layerId) { this->m_layerId = layerId; }
	short getLayerId() { return this->m_layerId; }
	void setViewName(const char *viewName) { this->m_viewName = viewName; }
	const char *getViewName() { return this->m_viewName; }
	void initExecution();
	void deinitExecution();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};

class RenderLayersAOOperation : public RenderLayersProg {
public:
	RenderLayersAOOperation(const char *passName, SocketDataCategory type, int elementsize)
	 : RenderLayersProg(passName, type, elementsize) {}
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};

class RenderLayersAlphaProg : public RenderLayersProg {
public:
	RenderLayersAlphaProg(const char *passName, SocketDataCategory type, int elementsize)
	 : RenderLayersProg(passName, type, elementsize) {}
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};

class RenderLayersDepthProg : public RenderLayersProg {
public:
	RenderLayersDepthProg(const char *passName, SocketDataCategory type, int elementsize)
	 : RenderLayersProg(passName, type, elementsize) {}
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};

CCL_NAMESPACE_END
#endif
