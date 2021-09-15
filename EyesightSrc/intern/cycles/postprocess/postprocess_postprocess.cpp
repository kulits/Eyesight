

#include "postprocess/postprocess_postprocess.h"



//#include "blt_translation.h"

#include "postprocess/postprocess_converter.h"
#include "postprocess/postprocess_nodeoperationbuilder.h"
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_executiongroup.h"
//#include "postprocess/postprocess_workscheduler.h"
#include "postprocess/postprocess_readbufferoperation.h"
#include "postprocess/postprocess_debug.h"

#include "postprocess/postprocess_alphaovernode.h"
#include "postprocess/postprocess_bilateralblurnode.h"
#include "postprocess/postprocess_blurnode.h"
#include "postprocess/postprocess_bokehblurnode.h"
#include "postprocess/postprocess_bokehimagenode.h"
#include "postprocess/postprocess_boxmasknode.h"
#include "postprocess/postprocess_brightnessnode.h"
#include "postprocess/postprocess_channelmattenode.h"
#include "postprocess/postprocess_chromamattenode.h"
#include "postprocess/postprocess_colorbalancenode.h"
#include "postprocess/postprocess_colorcorrectionnode.h"
#include "postprocess/postprocess_colorcurvenode.h"
#include "postprocess/postprocess_colormattenode.h"
#include "postprocess/postprocess_colornode.h"
#include "postprocess/postprocess_colorrampnode.h"
#include "postprocess/postprocess_colorspillnode.h"
#include "postprocess/postprocess_colortobwnode.h"
#include "postprocess/postprocess_combinecolornode.h"
#include "postprocess/postprocess_compositornode.h"
#include "postprocess/postprocess_convertalphanode.h"
//#include "postprocess/postprocess_cornerpinnode.h"
#include "postprocess/postprocess_cropnode.h"
#include "postprocess/postprocess_defocusnode.h"
#include "postprocess/postprocess_despecklenode.h"
#include "postprocess/postprocess_differencemattenode.h"
#include "postprocess/postprocess_dilateerodenode.h"
#include "postprocess/postprocess_directionalblurnode.h"
#include "postprocess/postprocess_displacenode.h"
#include "postprocess/postprocess_distancemattenode.h"
#include "postprocess/postprocess_doubleedgemasknode.h"
#include "postprocess/postprocess_ellipsemasknode.h"
#include "postprocess/postprocess_filternode.h"
#include "postprocess/postprocess_flipnode.h"
#include "postprocess/postprocess_gammanode.h"
#include "postprocess/postprocess_glarenode.h"
#include "postprocess/postprocess_huesaturationvaluenode.h"
#include "postprocess/postprocess_idmasknode.h"
#include "postprocess/postprocess_imagenode.h"
#include "postprocess/postprocess_inpaintnode.h"
#include "postprocess/postprocess_invertnode.h"
//#include "postprocess/postprocess_keyingnode.h"
#include "postprocess/postprocess_lensdistortionnode.h"
#include "postprocess/postprocess_luminancemattenode.h"
#include "postprocess/postprocess_mathnode.h"
#include "postprocess/postprocess_maprangenode.h"
#include "postprocess/postprocess_mapuvnode.h"
#include "postprocess/postprocess_mapvaluenode.h"
#include "postprocess/postprocess_mixnode.h"
#include "postprocess/postprocess_normalnode.h"
#include "postprocess/postprocess_normalizenode.h"
#include "postprocess/postprocess_outputfilenode.h"
#include "postprocess/postprocess_pixelatenode.h"
#include "postprocess/postprocess_renderlayersnode.h"
#include "postprocess/postprocess_rotatenode.h"
#include "postprocess/postprocess_scalenode.h"
#include "postprocess/postprocess_separatecolornode.h"
#include "postprocess/postprocess_setalphanode.h"
#include "postprocess/postprocess_socketproxynode.h"
#include "postprocess/postprocess_splitviewernode.h"
#include "postprocess/postprocess_sunbeamsnode.h"
#include "postprocess/postprocess_switchnode.h"
#include "postprocess/postprocess_timenode.h"
#include "postprocess/postprocess_tonemapnode.h"
#include "postprocess/postprocess_transformnode.h"
#include "postprocess/postprocess_translatenode.h"
#include "postprocess/postprocess_valuenode.h"
#include "postprocess/postprocess_vectornode.h"
#include "postprocess/postprocess_vectorblurnode.h"
#include "postprocess/postprocess_viewernode.h"
#include "postprocess/postprocess_viewlevelsnode.h"
#include "postprocess/postprocess_zcombinenode.h"


//#ifdef WITH_CXX_GUARDEDALLOC
//#include "MEM_guardedalloc.h"
//#endif
//#include "PIL_time.h"
//#include "BLI_utildefines.h"
#include "util/util_bli_utildefines.h"
//extern "C" {
//#include "BKE_node.h"
//}
#include "util/util_task.h"
#include "util/util_function.h"
#include "util/util_image.h"
#include "util/util_path.h"
#include "util/util_texture.h"
#include "util/util_foreach.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(Postprocess)
{
    NodeType *type = NodeType::add("postprocess", create);

    static NodeEnum quality_enum;
    quality_enum.insert("high", COM_QUALITY_HIGH);
    quality_enum.insert("medium", COM_QUALITY_MEDIUM);
    quality_enum.insert("low", COM_QUALITY_LOW);
    SOCKET_ENUM(quality, "Quality", quality_enum, COM_QUALITY_HIGH);

    SOCKET_INT(chunk_size, "Chunks", 256);

    SOCKET_BOOLEAN(use_opencl, "UseOpenCL", false);
    SOCKET_BOOLEAN(use_groupnode_buffer, "UseGroupNodeBuffer", false);

    return type;
}


Postprocess::Postprocess()
    : Node( node_type )
    , m_context(*this)
{
    quality = COM_QUALITY_HIGH;
    chunk_size = 256;
    use_opencl = false;
    use_groupnode_buffer = false;
    memset(&view_settings, 0, sizeof(view_settings));
    memset(&display_settings, 0, sizeof(display_settings));
    m_eState = STATE_INITIALIZED;

    NODE_DEFINE_ENFORCE(PostprocessAlphaOverNode);
    NODE_DEFINE_ENFORCE(PostprocessBilateralBlurNode);
    NODE_DEFINE_ENFORCE(PostprocessBlurNode);
    NODE_DEFINE_ENFORCE(PostprocessBokehBlurNode);
    NODE_DEFINE_ENFORCE(PostprocessBokehImageNode);
    NODE_DEFINE_ENFORCE(PostprocessBoxMaskNode);
    NODE_DEFINE_ENFORCE(PostprocessBrightnessNode);
    NODE_DEFINE_ENFORCE(PostprocessChannelMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessChromaMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessColorBalanceNode);
    NODE_DEFINE_ENFORCE(PostprocessColorCorrectionNode);
    NODE_DEFINE_ENFORCE(PostprocessColorCurveNode);
    NODE_DEFINE_ENFORCE(PostprocessColorMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessColorNode);
    NODE_DEFINE_ENFORCE(PostprocessColorRampNode);
    NODE_DEFINE_ENFORCE(PostprocessColorSpillNode);
    NODE_DEFINE_ENFORCE(PostprocessColorToBWNode);
    NODE_DEFINE_ENFORCE(PostprocessCombineRGBANode);
    NODE_DEFINE_ENFORCE(PostprocessCombineHSVANode);
    NODE_DEFINE_ENFORCE(PostprocessCombineYCCANode);
    NODE_DEFINE_ENFORCE(PostprocessCombineYUVANode);
    NODE_DEFINE_ENFORCE(PostprocessCompositorNode);
    NODE_DEFINE_ENFORCE(PostprocessConvertAlphaNode);
    //NODE_DEFINE_ENFORCE(PostprocessCornerPinNode);
    NODE_DEFINE_ENFORCE(PostprocessCropNode);
    NODE_DEFINE_ENFORCE(PostprocessDefocusNode);
    NODE_DEFINE_ENFORCE(PostprocessDespeckleNode);
    NODE_DEFINE_ENFORCE(PostprocessDifferenceMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessDilateErodeNode);
    NODE_DEFINE_ENFORCE(PostprocessDirectionalBlurNode);
    NODE_DEFINE_ENFORCE(PostprocessDisplaceNode);
    NODE_DEFINE_ENFORCE(PostprocessDistanceMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessDoubleEdgeMaskNode);
    NODE_DEFINE_ENFORCE(PostprocessEllipseMaskNode);
    NODE_DEFINE_ENFORCE(PostprocessFilterNode);
    NODE_DEFINE_ENFORCE(PostprocessFlipNode);
    NODE_DEFINE_ENFORCE(PostprocessGammaNode);
    NODE_DEFINE_ENFORCE(PostprocessGlareNode);
    NODE_DEFINE_ENFORCE(PostprocessHueSaturationValueNode);
    NODE_DEFINE_ENFORCE(PostprocessIDMaskNode);
    NODE_DEFINE_ENFORCE(PostprocessImageNode);
    NODE_DEFINE_ENFORCE(PostprocessInpaintNode);
    NODE_DEFINE_ENFORCE(PostprocessInvertNode);
    //NODE_DEFINE_ENFORCE(PostprocessKeyingNode);
    NODE_DEFINE_ENFORCE(PostprocessLensDistortionNode);
    NODE_DEFINE_ENFORCE(PostprocessLuminanceMatteNode);
    NODE_DEFINE_ENFORCE(PostprocessMathNode);
    NODE_DEFINE_ENFORCE(PostprocessMapRangeNode);
    NODE_DEFINE_ENFORCE(PostprocessMapUVNode);
    NODE_DEFINE_ENFORCE(PostprocessMapValueNode);
    NODE_DEFINE_ENFORCE(PostprocessMixNode);
    NODE_DEFINE_ENFORCE(PostprocessNormalNode);
    NODE_DEFINE_ENFORCE(PostprocessNormalizeNode);
    NODE_DEFINE_ENFORCE(PostprocessOutputFileNode);
    NODE_DEFINE_ENFORCE(PostprocessPixelateNode);
    NODE_DEFINE_ENFORCE(PostprocessRenderLayersNode);
    NODE_DEFINE_ENFORCE(PostprocessRotateNode);
    NODE_DEFINE_ENFORCE(PostprocessScaleNode);
    NODE_DEFINE_ENFORCE(PostprocessSeparateRGBANode);
    NODE_DEFINE_ENFORCE(PostprocessSeparateHSVANode);
    NODE_DEFINE_ENFORCE(PostprocessSeparateYCCANode);
    NODE_DEFINE_ENFORCE(PostprocessSeparateYUVANode);
    NODE_DEFINE_ENFORCE(PostprocessSetAlphaNode);
    NODE_DEFINE_ENFORCE(PostprocessSplitViewerNode);
    NODE_DEFINE_ENFORCE(PostprocessSunBeamsNode);
    NODE_DEFINE_ENFORCE(PostprocessSwitchNode);
    NODE_DEFINE_ENFORCE(PostprocessTimeNode);
    NODE_DEFINE_ENFORCE(PostprocessTonemapNode);
    NODE_DEFINE_ENFORCE(PostprocessTransformNode);
    NODE_DEFINE_ENFORCE(PostprocessTranslateNode);
    NODE_DEFINE_ENFORCE(PostprocessValueNode);
    NODE_DEFINE_ENFORCE(PostprocessVectorNode);
    NODE_DEFINE_ENFORCE(PostprocessVectorBlurNode);
    NODE_DEFINE_ENFORCE(PostprocessViewerNode);
    NODE_DEFINE_ENFORCE(PostprocessViewLevelsNode);
    NODE_DEFINE_ENFORCE(PostprocessZCombineNode);
}


//{{ robobeg : 2017-10-31
void Postprocess::prepare(const std::string& strBasePath, int resx, int resy, int bufx, int bufy, float focaldistance, PostprocessGraph* graph)
//Postprocess::Postprocess(RenderData *rd, Scene *scene, bNodeTree *editingtree, bool rendering, bool fastcalculation,
//                                 const ColorManagedViewSettings *viewSettings, const ColorManagedDisplaySettings *displaySettings,
//                                 const char *viewName)
////}} robobeg : 2017-10-31
{
    if (m_eState != STATE_INITIALIZED)
        return;

    this->m_context.setBasePath(strBasePath);

    this->m_context.setResolution(resx, resy, bufx, bufy);
    this->m_context.setFocalDistance(focaldistance);
	//this->m_context.setViewName(viewName);
    this->m_context.setViewName("");
//{{ robobeg : 2017-10-27
	//this->m_context.setScene(scene);
	//this->m_context.setbNodeTree(editingtree);
	//this->m_context.setPreviewHash(editingtree->previews);
	//this->m_context.setFastCalculation(fastcalculation);
//}} robobeg : 2017-10-27
	/* initialize the CompositorContext */
	//if (rendering) {
 //       this->m_context.setQuality((CompositorQuality)editingtree->render_quality);
	//}
	//else {
	//	this->m_context.setQuality((CompositorQuality)editingtree->edit_quality);
	//}
//{{ robobeg : 2017-10-31
	//this->m_context.setRendering(rendering);
//}} robobeg : 2017-10-31
//{{ robobeg : 2017-10-31
	//this->m_context.setHasActivePostprocessOpenCLDevices(WorkScheduler::hasGPUDevices() && (editingtree->flag & NTREE_COM_OPENCL));
    //this->m_context.setHasActivePostprocessOpenCLDevices(WorkScheduler::hasGPUDevices() && use_opencl);
    this->m_context.setHasActivePostprocessOpenCLDevices(false);

	//this->m_context.setRenderData(rd);
    this->m_context.setViewSettings(&view_settings);
    this->m_context.setDisplaySettings(&display_settings);
//}} robobeg : 2017-10-31

    this->m_context.setChunkSize(chunk_size);

	{
//{{ robobeg : 2017-10-31
		//NodeOperationBuilder builder(&m_context, editingtree);
        NodeOperationBuilder builder(&m_context, graph);
//}} robobeg : 2017-10-31
		builder.convertToOperations(this);
	}

	unsigned int index;
	unsigned int resolution[2];

//{{ robobeg : 2017-10-27
	//rctf *viewer_border = &editingtree->viewer_border;
	//bool use_viewer_border = (editingtree->flag & NTREE_VIEWER_BORDER) &&
	//                         viewer_border->xmin < viewer_border->xmax &&
	//                         viewer_border->ymin < viewer_border->ymax;

	//editingtree->stats_draw(editingtree->sdh, IFACE_("Compositing | Determining resolution"));
//}} robobeg : 2017-10-27
	for (index = 0; index < this->m_groups.size(); index++) 
    {
		resolution[0] = 0;
		resolution[1] = 0;
		ExecutionGroup *executionGroup = this->m_groups[index];
		executionGroup->determineResolution(resolution);

//{{ robobeg : 2017-10-31
		//if (rendering) 
  //      {
		//	/* case when cropping to render border happens is handled in
		//	 * compositor output and render layer nodes
		//	 */
		//	if ((rd->mode & R_BORDER) && !(rd->mode & R_CROP)) {
		//		executionGroup->setRenderBorder(rd->border.xmin, rd->border.xmax,
		//		                                rd->border.ymin, rd->border.ymax);
		//	}
		//}
//}} robobeg : 2017-10-31

//{{ robobeg : 2017-10-27
		//if (use_viewer_border) {
		//	executionGroup->setViewerBorder(viewer_border->xmin, viewer_border->xmax,
		//	                                viewer_border->ymin, viewer_border->ymax);
		//}
//}} robobeg : 2017-10-27
	}

//	DebugInfo::graphviz(this);

    m_eState = STATE_PREPARED;
}


void        Postprocess::reset_to_prepare()
{
    if (m_eState == STATE_EXECUTED)
        m_eState = STATE_PREPARED;
}

Postprocess::~Postprocess()
{
	unsigned int index;
	for (index = 0; index < this->m_operations.size(); index++) {
		NodeOperation *operation = this->m_operations[index];
		delete operation;
	}
	this->m_operations.clear();
	for (index = 0; index < this->m_groups.size(); index++) {
		ExecutionGroup *group = this->m_groups[index];
		delete group;
	}
	this->m_groups.clear();

    delete_images();
}

void Postprocess::set_operations(const Operations &operations, const Groups &groups)
{
	m_operations = operations;
	m_groups = groups;
}

void Postprocess::execute()
{
//{{ robobeg : 2017-10-28
//{{ robobeg : 2017-10-28
	//const bNodeTree *editingtree = this->m_context.getbNodeTree();
	//editingtree->stats_draw(editingtree->sdh, IFACE_("Compositing | Initializing execution"));
//}} robobeg : 2017-10-28
    if (m_eState != STATE_PREPARED)
        return;




	DebugInfo::execute_started(this);
	
	unsigned int order = 0;
	for (auto iter = this->m_operations.begin(); iter != this->m_operations.end(); ++iter) {
		NodeOperation *operation = *iter;
		if (operation->isReadBufferOperation()) {
			ReadBufferOperation *readOperation = (ReadBufferOperation *)operation;
			readOperation->setOffset(order);
			order++;
		}
	}
	unsigned int index;

	// First allocale all write buffer
	for (index = 0; index < this->m_operations.size(); index++) {
		NodeOperation *operation = this->m_operations[index];
		if (operation->isWriteBufferOperation()) 
        {
//{{ robobeg : 2017-10-28
			//operation->setbNodeTree(this->m_context.getbNodeTree());
//}} robobeg : 2017-10-28
			operation->initExecution();
		}
	}
	// Connect read buffers to their write buffers
	for (index = 0; index < this->m_operations.size(); index++) {
		NodeOperation *operation = this->m_operations[index];
		if (operation->isReadBufferOperation()) {
			ReadBufferOperation *readOperation = (ReadBufferOperation *)operation;
			readOperation->updateMemoryBuffer();
		}
	}
	// initialize other operations
	for (index = 0; index < this->m_operations.size(); index++) {
		NodeOperation *operation = this->m_operations[index];
		if (!operation->isWriteBufferOperation()) 
        {
//{{ robobeg : 2017-10-28
			//operation->setbNodeTree(this->m_context.getbNodeTree());
//}} robobeg : 2017-10-28
			operation->initExecution();
		}
	}
	for (index = 0; index < this->m_groups.size(); index++) {
		ExecutionGroup *executionGroup = this->m_groups[index];
		executionGroup->setChunksize(this->m_context.getChunksize());
		executionGroup->initExecution();
	}

//{{ robobeg : 2017-11-01
	//WorkScheduler::start(this->m_context);
    TaskScheduler::init(0);

//{{ robobeg: 2017 - 10 - 31
	//executeGroups(COM_PRIORITY_HIGH);
	//if (!this->getContext().isFastCalculation()) 
 //   {
	//	executeGroups(COM_PRIORITY_MEDIUM);
	//	executeGroups(COM_PRIORITY_LOW);
	//}
    executeGroups();
//}} robobeg: 2017 - 10 - 31

//{{ robobeg : 2017-11-01
	//WorkScheduler::finish();
	//WorkScheduler::stop();
    wait_until_finish();
//}} robobeg : 2017-11-01

    TaskScheduler::exit();

//{{ robobeg : 2017-10-29
	//editingtree->stats_draw(editingtree->sdh, IFACE_("Compositing | De-initializing execution"));
//}} robobeg : 2017-10-29
	for (index = 0; index < this->m_operations.size(); index++) {
		NodeOperation *operation = this->m_operations[index];
		operation->deinitExecution();
	}
	for (index = 0; index < this->m_groups.size(); index++) {
		ExecutionGroup *executionGroup = this->m_groups[index];
		executionGroup->deinitExecution();
	}

    delete_images();

    m_eState = STATE_EXECUTED;
}

//{{ robobeg : 2017-10-31
//void Postprocess::executeGroups(CompositorPriority priority)
//{
//	unsigned int index;
//	vector<ExecutionGroup *> executionGroups;
//	this->findOutputExecutionGroup(&executionGroups, priority);
//
//	for (index = 0; index < executionGroups.size(); index++) {
//		ExecutionGroup *group = executionGroups[index];
//		group->execute(this);
//	}
//}
void Postprocess::executeGroups()
{
    unsigned int index;
    vector<ExecutionGroup *> executionGroups;
    this->findOutputExecutionGroup(&executionGroups);

    for (index = 0; index < executionGroups.size(); index++) {
        ExecutionGroup *group = executionGroups[index];
        group->execute(this);
    }
}


static void _group_execute(ExecutionGroup* executionGroup, unsigned int chunkNumber, int thread_id)
{
    if (executionGroup == nullptr)
        return;

    rcti rect;
    executionGroup->determineChunkRect(&rect, chunkNumber);
    executionGroup->getOutputOperation()->executeRegion(&rect, chunkNumber);
    executionGroup->finalizeChunkExecution(chunkNumber, NULL);
}

void    Postprocess::schedule(ExecutionGroup* group, unsigned int chunkNumber)
{
    if (group == nullptr)
        return;

    std::shared_ptr<Task> spTask(new Task(function_bind(&_group_execute, group, chunkNumber, _1)));

    m_task_pool.push(spTask);

}


void    Postprocess::wait_until_finish()
{
    m_task_pool.wait(false, true);
}


//void Postprocess::findOutputExecutionGroup(vector<ExecutionGroup *> *result, CompositorPriority priority) const
//{
//	unsigned int index;
//	for (index = 0; index < this->m_groups.size(); index++) {
//		ExecutionGroup *group = this->m_groups[index];
//		if (group->isOutputExecutionGroup() && group->getRenderPriotrity() == priority) {
//			result->push_back(group);
//		}
//	}
//}
//}} robobeg : 2017-10-31

void Postprocess::findOutputExecutionGroup(vector<ExecutionGroup *> *result) const
{
	unsigned int index;
	for (index = 0; index < this->m_groups.size(); index++) {
		ExecutionGroup *group = this->m_groups[index];
		if (group->isOutputExecutionGroup()) {
			result->push_back(group);
		}
	}
}


template<typename DeviceType>
static bool _file_load_image(PostprocessImage<DeviceType> *img, TypeDesc::BASETYPE FileFormat, ImageDataType type, ImageInput *in
    , int width, int height, int depth, int components)
{

    vector<DeviceType>& tex_img = img->tex_img;
    typedef typename device_type_traits<DeviceType>::data_ctype StorageType;
    const StorageType alpha_one = (FileFormat == TypeDesc::UINT8) ? 255 : 1;

    /* Read RGBA pixels. */
    vector<StorageType> pixels_storage;
    StorageType *pixels;
    const size_t max_size = max(max(width, height), depth);
    if (max_size == 0) {
        /* Don't bother with invalid images. */
        return false;
    }
    tex_img.resize(width * height * depth);
    pixels = (StorageType*)tex_img.data();
    if (pixels == NULL) {
        /* Could be that we've run out of memory. */
        return false;
    }
    img->width = width;
    img->height = height;
    img->depth = depth;
    bool cmyk = false;
    const size_t num_pixels = ((size_t)width) * height * depth;
    {
        StorageType *readpixels = pixels;
        vector<StorageType> tmppixels;
        if (components > 4) {
            tmppixels.resize(((size_t)width)*height*components);
            readpixels = &tmppixels[0];
        }
        if (depth <= 1) {
            size_t scanlinesize = ((size_t)width)*components*sizeof(StorageType);
            in->read_image(FileFormat,
                (uchar*)readpixels + (height - 1)*scanlinesize,
                AutoStride,
                -scanlinesize,
                AutoStride);
        }
        else {
            in->read_image(FileFormat, (uchar*)readpixels);
        }
        if (components > 4) {
            size_t dimensions = ((size_t)width)*height;
            for (size_t i = dimensions - 1, pixel = 0; pixel < dimensions; pixel++, i--) {
                pixels[i * 4 + 3] = tmppixels[i*components + 3];
                pixels[i * 4 + 2] = tmppixels[i*components + 2];
                pixels[i * 4 + 1] = tmppixels[i*components + 1];
                pixels[i * 4 + 0] = tmppixels[i*components + 0];
            }
            tmppixels.clear();
        }
        cmyk = strcmp(in->format_name(), "jpeg") == 0 && components == 4;
    }

    /* Check if we actually have a float4 slot, in case components == 1,
    * but device doesn't support single channel textures.
    */
    bool is_rgba = (type == IMAGE_DATA_TYPE_FLOAT4 ||
        type == IMAGE_DATA_TYPE_HALF4 ||
        type == IMAGE_DATA_TYPE_BYTE4);
    if (is_rgba) {
        if (cmyk) {
            /* CMYK */
            for (size_t i = num_pixels - 1, pixel = 0; pixel < num_pixels; pixel++, i--) {
                pixels[i * 4 + 2] = (pixels[i * 4 + 2] * pixels[i * 4 + 3]) / 255;
                pixels[i * 4 + 1] = (pixels[i * 4 + 1] * pixels[i * 4 + 3]) / 255;
                pixels[i * 4 + 0] = (pixels[i * 4 + 0] * pixels[i * 4 + 3]) / 255;
                pixels[i * 4 + 3] = alpha_one;
            }
        }
        else if (components == 2) {
            /* grayscale + alpha */
            for (size_t i = num_pixels - 1, pixel = 0; pixel < num_pixels; pixel++, i--) {
                pixels[i * 4 + 3] = pixels[i * 2 + 1];
                pixels[i * 4 + 2] = pixels[i * 2 + 0];
                pixels[i * 4 + 1] = pixels[i * 2 + 0];
                pixels[i * 4 + 0] = pixels[i * 2 + 0];
            }
        }
        else if (components == 3) {
            /* RGB */
            for (size_t i = num_pixels - 1, pixel = 0; pixel < num_pixels; pixel++, i--) {
                pixels[i * 4 + 3] = alpha_one;
                pixels[i * 4 + 2] = pixels[i * 3 + 2];
                pixels[i * 4 + 1] = pixels[i * 3 + 1];
                pixels[i * 4 + 0] = pixels[i * 3 + 0];
            }
        }
        else if (components == 1) {
            /* grayscale */
            for (size_t i = num_pixels - 1, pixel = 0; pixel < num_pixels; pixel++, i--) {
                pixels[i * 4 + 3] = alpha_one;
                pixels[i * 4 + 2] = pixels[i];
                pixels[i * 4 + 1] = pixels[i];
                pixels[i * 4 + 0] = pixels[i];
            }
        }
        //if (img->use_alpha == false) {
        //    for (size_t i = num_pixels - 1, pixel = 0; pixel < num_pixels; pixel++, i--) {
        //        pixels[i * 4 + 3] = alpha_one;
        //    }
        //}
    }
    /* Make sure we don't have buggy values. */
    if (FileFormat == TypeDesc::FLOAT) {
        /* For RGBA buffers we put all channels to 0 if either of them is not
        * finite. This way we avoid possible artifacts caused by fully changed
        * hue.
        */
        if (is_rgba) {
            for (size_t i = 0; i < num_pixels; i += 4) {
                StorageType *pixel = &pixels[i * 4];
                if (!isfinite((float) pixel[0]) ||
                    !isfinite((float)pixel[1]) ||
                    !isfinite((float)pixel[2]) ||
                    !isfinite((float)pixel[3]))
                {
                    pixel[0] = 0;
                    pixel[1] = 0;
                    pixel[2] = 0;
                    pixel[3] = 0;
                }
            }
        }
        else {
            for (size_t i = 0; i < num_pixels; ++i) {
                StorageType *pixel = &pixels[i];
                if (!isfinite((float)pixel[0])) {
                    pixel[0] = 0;
                }
            }
        }
    }
    return true;
}




const PostprocessImageBase* Postprocess::add_image(const string& filename)
{
    if (filename.empty() == true)
        return nullptr;

    std::string strFilename = path_standardize(filename);
    if (strFilename.empty() == true)
        return nullptr;

    int index = 0;
    for (; index < (int)m_vecImages.size(); index++)
    {
        if (m_vecImages[index]->filename == strFilename)
            return m_vecImages[index];
    }

    if (!path_exists(strFilename) || path_is_directory(strFilename))
        return nullptr;

    /* load image from file through OIIO */
    ImageInput* in = ImageInput::create(strFilename);

    if (in == nullptr)
        return nullptr;

    ImageSpec spec = ImageSpec();

    if (!in->open(strFilename, spec))
    {
        delete in;
        return nullptr;
    }

    int width = 0;
    int height = 0;
    int depth = 0;
    int components = 0;
    bool is_linear = false;
    ImageDataType type = IMAGE_DATA_TYPE_BYTE;

    int comp_size = 1;
    {
        bool is_float = false;
        bool is_half = false;
        

        /* check the main format, and channel formats;
        * if any take up more than one byte, we'll need a float texture slot */
        if (spec.format.basesize() > 1)
        {
            is_float = true;
            is_linear = true;
        }

        for (size_t channel = 0; channel < spec.channelformats.size(); channel++) {
            if (spec.channelformats[channel].basesize() > 1) {
                is_float = true;
                is_linear = true;
            }
        }

        /* check if it's half float */
        if (spec.format == TypeDesc::HALF)
            is_half = true;

        width = spec.width;
        height = spec.height;
        depth = spec.depth;
        components = spec.nchannels;

        /* basic color space detection, not great but better than nothing
        * before we do OpenColorIO integration */
        if (is_float)
        {
            string colorspace = spec.get_string_attribute("oiio:ColorSpace");

            is_linear = !(colorspace == "sRGB" ||
                colorspace == "GammaCorrected" ||
                (colorspace == "" &&
                (strcmp(in->format_name(), "png") == 0 ||
                strcmp(in->format_name(), "tiff") == 0 ||
                strcmp(in->format_name(), "dpx") == 0 ||
                strcmp(in->format_name(), "jpeg2000") == 0)));
        }
        else {
            is_linear = false;
        }
        if (is_half)
            type = (components > 1) ? IMAGE_DATA_TYPE_HALF4 : IMAGE_DATA_TYPE_HALF;
        else if (is_float)
            type = (components > 1) ? IMAGE_DATA_TYPE_FLOAT4 : IMAGE_DATA_TYPE_FLOAT;
        else
            type = (components > 1) ? IMAGE_DATA_TYPE_BYTE4 : IMAGE_DATA_TYPE_BYTE;
    }

    PostprocessImageBase* pImageBase = nullptr;
    switch (type)
    {
    case IMAGE_DATA_TYPE_FLOAT4:
    {
        PostprocessImage<float4>* pImage = new PostprocessImage<float4>;
        pImage->linear = is_linear;
        if (!_file_load_image<float4>(pImage, TypeDesc::FLOAT, type, in, width, height, depth, components))
        {
            vector<float4>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            float *pixels = (float*)tex_img.data();
            pImage->width = pImage->height = pImage->depth = 1;


            pixels[0] = TEX_IMAGE_MISSING_R;
            pixels[1] = TEX_IMAGE_MISSING_G;
            pixels[2] = TEX_IMAGE_MISSING_B;
            pixels[3] = TEX_IMAGE_MISSING_A;
        }
        pImageBase = pImage;
    }
    break;
    case IMAGE_DATA_TYPE_FLOAT:
    {
        PostprocessImage<float>* pImage = new PostprocessImage<float>;
        pImage->linear = is_linear;
        if (!_file_load_image<float>(pImage, TypeDesc::FLOAT, type, in, width, height, depth, components))
        {
            vector<float>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            float *pixels = (float*)tex_img.data();
            pImage->width = pImage->height = pImage->depth = 1;

            pixels[0] = TEX_IMAGE_MISSING_R;
        }
        pImageBase = pImage;
    }
    break;
    case IMAGE_DATA_TYPE_BYTE4:
    {
        PostprocessImage<uchar4>* pImage = new PostprocessImage<uchar4>;
        pImage->linear = is_linear;
        if (!_file_load_image<uchar4>(pImage, TypeDesc::UINT8, type, in, width, height, depth, components))
        {
            vector<uchar4>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            uchar *pixels = (uchar*)tex_img.data();
            pImage->width = pImage->height = pImage->depth = 1;

            pixels[0] = (TEX_IMAGE_MISSING_R * 255);
            pixels[1] = (TEX_IMAGE_MISSING_G * 255);
            pixels[2] = (TEX_IMAGE_MISSING_B * 255);
            pixels[3] = (TEX_IMAGE_MISSING_A * 255);
        }
        pImageBase = pImage;
    }
    break;
    case IMAGE_DATA_TYPE_HALF4:
    {
        PostprocessImage<half4>* pImage = new PostprocessImage<half4>;
        pImage->linear = is_linear;
        if (!_file_load_image<half4>(pImage, TypeDesc::HALF, type, in, width, height, depth, components))
        {
            vector<half4>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            half *pixels = (half*)tex_img.data();
            pImage->width = pImage->height = pImage->depth = 1;


            pixels[0] = TEX_IMAGE_MISSING_R;
            pixels[1] = TEX_IMAGE_MISSING_G;
            pixels[2] = TEX_IMAGE_MISSING_B;
            pixels[3] = TEX_IMAGE_MISSING_A;
        }
        pImageBase = pImage;
    }
    break;
    case IMAGE_DATA_TYPE_HALF:
    {
        PostprocessImage<half>* pImage = new PostprocessImage<half>;
        pImage->linear = is_linear;
        if (!_file_load_image<half>(pImage, TypeDesc::HALF, type, in, width, height, depth, components))
        {
            vector<half>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            half *pixels = (half*)tex_img.data();
            pImage->width = pImage->height = pImage->depth = 1;

            pixels[0] = TEX_IMAGE_MISSING_R;
        }
        pImageBase = pImage;
    }
    break;
    case IMAGE_DATA_TYPE_BYTE:
    default:
    {
        PostprocessImage<uchar>* pImage = new PostprocessImage<uchar>;
        pImage->linear = is_linear;
        if (!_file_load_image<uchar>(pImage, TypeDesc::UINT8, type, in, width, height, depth, components))
        {
            vector<uchar>& tex_img = pImage->tex_img;
            /* on failure to load, we set a 1x1 pixels pink image */
            tex_img.resize(1);
            uchar *pixels = (uchar*)tex_img.data();

            pixels[0] = (TEX_IMAGE_MISSING_R * 255);
        }
        pImageBase = pImage;
    }
    break;
    }

    m_vecImages.push_back(pImageBase);
    delete in;
    return pImageBase;
}


void Postprocess::delete_images()
{
    foreach(PostprocessImageBase* pImage, m_vecImages)
    {
        if (pImage == nullptr)
            delete pImage;
    }
    m_vecImages.clear();
}

CCL_NAMESPACE_END

