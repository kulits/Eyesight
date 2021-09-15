


#ifndef _POSTPROCESS_ImageOperation_h
#define _POSTPROCESS_ImageOperation_h

#include "postprocess/postprocess_nodeoperation.h"
//#include "BLI_listbase.h"
//#include "BKE_image.h"
//extern "C" {
//#  include "RE_pipeline.h"
//#  include "RE_shader_ext.h"
//#  include "RE_render_ext.h"
////#  include "MEM_guardedalloc.h"
//}

#include "postprocess/postprocess_image.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief Base class for all image operations
 */
class BaseImageOperation : public NodeOperation 
{
protected:
	//ImBuf *m_buffer;
	//Image *m_image;
	//ImageUser *m_imageUser;
	//float *m_imageFloatBuffer;
	//unsigned int *m_imageByteBuffer;
	//float *m_depthBuffer;
	//int m_imageheight;
	//int m_imagewidth;
	//int m_framenumber;
	//int m_numberOfChannels;
	//const RenderData *m_rd;
	//const char *m_viewName;
    const PostprocessImageBase* m_pImage;

	BaseImageOperation();
	/**
	 * Determine the output resolution. The resolution is retrieved from the Renderer
	 */
	void determineResolution(unsigned int resolution[2], unsigned int preferredResolution[2]);
	
	//virtual ImBuf *getImBuf();

public:


	
	void initExecution();
	void deinitExecution();

    //void    setImagePath(strImagePath);
    void        setImage(const PostprocessImageBase* pImage) { m_pImage = pImage;  }

	//void setImage(Image *image) { this->m_image = image; }
	//void setImageUser(ImageUser *imageuser) { this->m_imageUser = imageuser; }

	//void setRenderData(const RenderData *rd) { this->m_rd = rd; }
	//void setViewName(const char *viewName) { this->m_viewName = viewName; }
	//void setFramenumber(int framenumber) { this->m_framenumber = framenumber; }
};

class ImageOperation : public BaseImageOperation {
public:
	/**
	 * Constructor
	 */
	ImageOperation();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};
class ImageAlphaOperation : public BaseImageOperation {
public:
	/**
	 * Constructor
	 */
	ImageAlphaOperation();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};
class ImageDepthOperation : public BaseImageOperation {
public:
	/**
	 * Constructor
	 */
	ImageDepthOperation();
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
};
CCL_NAMESPACE_END
#endif
