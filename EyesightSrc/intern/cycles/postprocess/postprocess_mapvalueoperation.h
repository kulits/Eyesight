

#ifndef _POSTPROCESS_MapValueOperation_h
#define _POSTPROCESS_MapValueOperation_h
#include "postprocess/postprocess_nodeoperation.h"

CCL_NAMESPACE_BEGIN

/**
 * this program converts an input color to an output value.
 * it assumes we are in sRGB color space.
 */
class MapValueOperation : public NodeOperation 
{
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader    *m_inputOperation;
    float               offset;
    float               size;
    bool                use_min;
    float               min;
    bool                use_max;
    float               max;

	//TexMapping *m_settings;
public:
	/**
	 * Default constructor
	 */
	MapValueOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixelSampled(float output[4], float x, float y, PixelSampler sampler);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();
	
	/**
	 * @brief set the TexMapping settings
	 */
	//void setSettings(TexMapping *settings) { this->m_settings = settings; }
    void setSettings(float offset_, float size_, bool use_min_, float min_, bool use_max_, float max_)
    {
        offset = offset_;
        size = size_;
        use_min = use_min_;
        min = min_;
        use_max = use_max_;
        max = max_;
    }

};
CCL_NAMESPACE_END
#endif
