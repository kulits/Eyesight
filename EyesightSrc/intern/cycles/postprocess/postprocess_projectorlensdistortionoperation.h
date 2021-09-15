
#ifndef _POSTPROCESS_ProjectorLensDistortionOperation_h
#define _POSTPROCESS_ProjectorLensDistortionOperation_h
#include "postprocess/postprocess_nodeoperation.h"
//#include "DNA_node_types.h"

CCL_NAMESPACE_BEGIN


class ProjectorLensDistortionOperation : public NodeOperation {
private:
	/**
	 * Cached reference to the inputProgram
	 */
	SocketReader *m_inputProgram;
	
	float m_dispersion;
	bool m_dispersionAvailable;
	
	float m_kr, m_kr2;
public:
	ProjectorLensDistortionOperation();
	
	/**
	 * the inner loop of this program
	 */
	void executePixel(float output[4], int x, int y, void *data);
	
	/**
	 * Initialize the execution
	 */
	void initExecution();
	
	void *initializeTileData(rcti *rect);
	/**
	 * Deinitialize the execution
	 */
	void deinitExecution();
	
	bool determineDependingAreaOfInterest(rcti *input, ReadBufferOperation *readOperation, rcti *output);

	void updateDispersion();

};
CCL_NAMESPACE_END
#endif
