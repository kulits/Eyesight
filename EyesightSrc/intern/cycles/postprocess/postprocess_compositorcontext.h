

#ifndef _POSTPROCESS_CompositorContext_h
#define _POSTPROCESS_CompositorContext_h

#include <vector>
#include <string>
//#include "util/util_xml.h"
//#include "DNA_node_types.h"
#include "util/util_bli_color_types.h"
#include "util/util_bli_rect.h"
//#include "DNA_scene_types.h"
#include "postprocess/postprocess_defines.h"


CCL_NAMESPACE_BEGIN


/**
 * @brief Overall context of the compositor
 */

class Scene;
class Postprocess;

class CompositorContext {
private:
	/**
	 * @brief The rendering field describes if we are rendering (F12) or if we are editing (Node editor)
	 * This field is initialized in Postprocess and must only be read from that point on.
	 * @see Postprocess
	 */
//{{ robobeg : 2017-10-31
	//bool m_rendering;
//}} robobeg : 2017-10-31

	/**
	 * @brief The quality of the composite.
	 * This field is initialized in Postprocess and must only be read from that point on.
	 * @see Postprocess
	 */
	CompositorQuality m_quality;

//{{ robobeg : 2017-10-31
	//Scene *m_scene;
//}} robobeg : 2017-10-31

	/**
	 * @brief Reference to the render data that is being composited.
	 * This field is initialized in Postprocess and must only be read from that point on.
	 * @see Postprocess
	 */
	//RenderData *m_rd;

	/**
	 * @brief reference to the bNodeTree
	 * This field is initialized in Postprocess and must only be read from that point on.
	 * @see Postprocess
	 */
//{{ robobeg : 2017-10-26
	//bNodeTree *m_bnodetree;
    int             m_iChunkSize;
//}} robobeg : 2017-10-26

	/**
	 * @brief Preview image hash table
	 * This field is initialized in Postprocess and must only be read from that point on.
	 */
//{{ robobeg : 2017-10-26
	//bNodeInstanceHash *m_previews;
//}} robobeg : 2017-10-26

	/**
	 * @brief does this system have active opencl devices?
	 */
	bool m_hasActivePostprocessOpenCLDevices;

	/**
	 * @brief Skip slow nodes
	 */
//{{ robobeg : 2017-10-27
	//bool m_fastCalculation;
//}} robobeg : 2017-10-27

	/* @brief color management settings */
	const ColorManagedViewSettings *m_viewSettings;
	const ColorManagedDisplaySettings *m_displaySettings;

    std::string m_strBasePath;

    int         m_iResolutionX;
    int         m_iResolutionY;
    int         m_iBufferX;
    int         m_iBufferY;

    float       m_fFocalDistance;

	/**
	 * @brief active rendering view name
	 */
	const char *m_viewName;

    Postprocess& m_postprocess;

public:
	/**
	 * @brief constructor initializes the context with default values.
	 */
    CompositorContext(Postprocess& postprocess_);

    Postprocess& getPostprocess() const { return m_postprocess; }

	/**
	 * @brief set the rendering field of the context
	 */
//{{ robobeg : 2017-10-31
	//void setRendering(bool rendering) { this->m_rendering = rendering; }
//}} robobeg : 2017-10-31

	/**
	 * @brief get the rendering field of the context
	 */
//{{ robobeg : 2017-10-31
	//bool isRendering() const { return this->m_rendering; }
    bool isRendering() const { return true; }
//}} robobeg : 2017-10-31

	/**
	 * @brief set the scene of the context
	 */
//{{ robobeg : 2017-10-26
	//void setRenderData(RenderData *rd) { this->m_rd = rd; }
//}} robobeg : 2017-10-26

//{{ robobeg : 2017-10-26
	/**
	 * @brief set the bnodetree of the context
	 */
	//void setbNodeTree(bNodeTree *bnodetree) { this->m_bnodetree = bnodetree; }


	/**
	 * @brief get the bnodetree of the context
	 */
	//const bNodeTree *getbNodeTree() const { return this->m_bnodetree; }
//}} robobeg : 2017-10-26

	/**
	 * @brief get the scene of the context
	 */
//{{ robobeg : 2017-10-26
	//const RenderData *getRenderData() const { return this->m_rd; }

	
	//void setScene(Scene *scene) { m_scene = scene; }
	//Scene *getScene() const { return m_scene; }

	///**
	// * @brief set the preview image hash table
	// */
	//void setPreviewHash(bNodeInstanceHash *previews) { this->m_previews = previews; }

	///**
	// * @brief get the preview image hash table
	// */
	//bNodeInstanceHash *getPreviewHash() const { return this->m_previews; }
//}} robobeg : 2017-10-26

	/**
	 * @brief set view settings of color color management
	 */
	void setViewSettings(const ColorManagedViewSettings *viewSettings) { this->m_viewSettings = viewSettings; }

	/**
	 * @brief get view settings of color color management
	 */
	const ColorManagedViewSettings *getViewSettings() const { return this->m_viewSettings; }

	/**
	 * @brief set display settings of color color management
	 */
	void setDisplaySettings(const ColorManagedDisplaySettings *displaySettings) { this->m_displaySettings = displaySettings; }

	/**
	 * @brief get display settings of color color management
	 */
	const ColorManagedDisplaySettings *getDisplaySettings() const { return this->m_displaySettings; }

	/**
	 * @brief set the quality
	 */
	void setQuality(CompositorQuality quality) { this->m_quality = quality; }

	/**
	 * @brief get the quality
	 */
	const CompositorQuality getQuality() const { return this->m_quality; }

	/**
	 * @brief get the current framenumber of the scene in this context
	 */
//{{ robobeg : 2017-10-26
	//const int getFramenumber() const;
    const int getFramenumber() const { return 0; }
//}} robobeg : 2017-10-26

	/**
	 * @brief has this system active openclDevices?
	 */
	const bool getHasActivePostprocessOpenCLDevices() const { return this->m_hasActivePostprocessOpenCLDevices; }

	/**
	 * @brief set has this system active openclDevices?
	 */
	void setHasActivePostprocessOpenCLDevices(bool hasAvtivePostprocessOpenCLDevices) { this->m_hasActivePostprocessOpenCLDevices = hasAvtivePostprocessOpenCLDevices; }

	/**
	 * @brief get the active rendering view
	 */
	const char *getViewName() const { return this->m_viewName; }

	/**
	 * @brief set the active rendering view
	 */
	void setViewName(const char *viewName) { this->m_viewName = viewName; }




//{{ robobeg : 207-10-30

    const std::string& getBasePath() const { return m_strBasePath; }
    void setBasePath(const std::string& str) { m_strBasePath = str;  }

//	int getChunksize() const { return this->getbNodeTree()->chunksize; }
    int getChunksize() const { return this->m_iChunkSize; }
    void setChunkSize(int size) { this->m_iChunkSize = size;  }

    int   getResolutionX() const { return this->m_iResolutionX; }
    int   getResolutionY() const { return this->m_iResolutionY; }
    int   getBufferX() const { return this->m_iBufferX; }
    int   getBufferY() const { return this->m_iBufferY; }
    void  setResolution(int x, int y, int bx, int by )
    {
        this->m_iResolutionX = x;
        this->m_iResolutionY = y;
        this->m_iBufferX = bx;
        this->m_iBufferY = by;
    }

    void setFocalDistance(float f) { this->m_fFocalDistance = f;  }
    float getFocalDistance() const { return this->m_fFocalDistance; }
//}} robobeg : 207-10-30
	
    //{{ robobeg : 2017-10-26
	//void setFastCalculation(bool fastCalculation) {this->m_fastCalculation = fastCalculation;}
	//bool isFastCalculation() const { return this->m_fastCalculation; }
	//bool isGroupnodeBufferEnabled() const { return (this->getbNodeTree()->flag & NTREE_COM_GROUPNODE_BUFFER) != 0; }
    bool isGroupnodeBufferEnabled() const { return true; }
//}} robobeg : 2017-10-26
};


CCL_NAMESPACE_END
#endif
