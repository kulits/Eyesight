

#ifndef _POSTPROCESS_CompositorOperation_h
#define _POSTPROCESS_CompositorOperation_h
#include "postprocess/postprocess_nodeoperation.h"

//{{ robobeg : 2017-10-30
//#include "BLI_rect.h"
//#include "BLI_string.h"
#include "util/util_bli_rect.h"
#include "util/util_bli_string.h"
//}} robobeg : 2017-10-30

CCL_NAMESPACE_BEGIN


/**
 * @brief Compositor output operation
 */
class CompositorOperation : public NodeOperation {
private:
	/**
	 * @brief Scene name, used for getting the render output, includes 'SC' prefix.
	 */
//{{ robobeg : 2017-10-30
	//char m_sceneName[MAX_ID_NAME];

	///**
	// * @brief local reference to the scene
	// */
	//const RenderData *m_rd;
//}} robobeg : 2017-10-30

	/**
	 * @brief reference to the output float buffer
	 */
	float *m_outputBuffer;

	/**
	 * @brief reference to the output depth float buffer
	 */
	float *m_depthBuffer;

	/**
	 * @brief local reference to the input image operation
	 */
	SocketReader *m_imageInput;

	/**
	 * @brief local reference to the input alpha operation
	 */
	SocketReader *m_alphaInput;

	/**
	 * @brief local reference to the depth operation
	 */
	SocketReader *m_depthInput;

	/**
	 * @brief Ignore any alpha input
	 */
	bool m_useAlphaInput;

	/**
	 * @brief operation is active for calculating final compo result
	 */
	bool m_active;

	/**
	 * @brief View name, used for multiview
	 */
	const char *m_viewName;
public:
	CompositorOperation();
	const bool isActiveCompositorOutput() const { return this->m_active; }
	void executeRegion(rcti *rect, unsigned int tileNumber);
//{{ robobeg : 2017-10-30
	//void setSceneName(const char *sceneName) { BLI_strncpy(this->m_sceneName, sceneName, sizeof(this->m_sceneName)); }
//}} robobeg : 2017-10-30
	void setViewName(const char *viewName) { this->m_viewName = viewName; }
//{{ robobeg : 2017-10-30
	//void setRenderData(const RenderData *rd) { this->m_rd = rd; }
//}} robobeg : 2017-10-30
	bool isOutputOperation(bool /*rendering*/) const { return this->isActiveCompositorOutput(); }
	void initExecution();
	void deinitExecution();
	//const CompositorPriority getRenderPriority() const { return COM_PRIORITY_MEDIUM; }
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	void setUseAlphaInput(bool value) { this->m_useAlphaInput = value; }
	void setActive(bool active) { this->m_active = active; }
};
CCL_NAMESPACE_END
#endif

