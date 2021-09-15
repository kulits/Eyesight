

#ifndef _POSTPROCESS_GlareBaseOperation_h
#define _POSTPROCESS_GlareBaseOperation_h

#include "postprocess/postprocess_singlethreadedoperation.h"
#include "util/util_bli_rect.h"

CCL_NAMESPACE_BEGIN



/* utility functions used by glare, tonemap and lens distortion */
/* soms macros for color handling */
typedef float fRGB[4];

/* TODO - replace with BLI_math_vector */
/* multiply c2 by color rgb, rgb as separate arguments */
#define fRGB_rgbmult(c, r, g, b) { c[0] *= (r);  c[1] *= (g);  c[2] *= (b); } (void)0


/* qdn: glare node */
struct NodeGlare 
{
    char quality, type, iter;
    /* XXX angle is only kept for backward/forward compatibility, was used for two different things, see T50736. */
    char size, star_45, streaks;
    float colmod, mix, threshold, fade;
    float angle_ofs;

    NodeGlare()
    {
        quality = 1;
        type = 2;
        iter = 3;
        colmod = 0.25;
        mix = 0;
        threshold = 1;
        star_45 = true;
        streaks = 4;
        angle_ofs = 0.0f;
        fade = 0.9;
        size = 8;
    }
};


class GlareBaseOperation : public SingleThreadedOperation {
private:
	/**
	 * @brief Cached reference to the inputProgram
	 */
	SocketReader *m_inputProgram;

	/**
	 * @brief settings of the glare node.
	 */
	NodeGlare   m_settings;
public:
	/**
	 * Initialize the execution
	 */
	void initExecution();

	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();

	void setGlareSettings(const NodeGlare& settings) 
    {
		this->m_settings = settings;
	}
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);

protected:
	GlareBaseOperation();

	virtual void generateGlare(float *data, MemoryBuffer *inputTile, const NodeGlare& settings) = 0;

	MemoryBuffer *createMemoryBuffer(rcti *rect);

};
CCL_NAMESPACE_END
#endif
