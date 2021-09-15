

#include "postprocess/postprocess_imagenode.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_imageoperation.h"
//#include "postprocess/postprocess_multilayerimageoperation.h"
#include "postprocess/postprocess_convertoperation.h"
//#include "bke_node.h"


#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_setvectoroperation.h"
#include "postprocess/postprocess_setcoloroperation.h"
#include "postprocess/postprocess_separatecolornode.h"

#include "util/util_bli_utildefines.h"
#include "util/util_image.h"
#include "util/util_path.h"
#include "util/util_string.h"
#include "util/util_types.h"
#include "util/util_bli_fileops.h"
#include "util/util_bli_path_util.h"


CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessImageNode)
{
    NodeType* type = NodeType::add("pp_image", create, NodeType::POSTPROCESS);

    SOCKET_STRING(filename, "Filename", ustring(""));
    SOCKET_BOOLEAN(use_straight_alpha_output, "UseStraightAlphaOutput", false);

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(alpha, "Alpha");
    SOCKET_OUT_FLOAT(z, "Depth");
    SOCKET_OUT_NORMAL(normal, "Normal");
    SOCKET_OUT_VECTOR(uv, "UV");
    SOCKET_OUT_VECTOR(vector, "Vector");
    SOCKET_OUT_COLOR4(color, "Color");
    SOCKET_OUT_COLOR4(diffuse, "Diffuse");
    SOCKET_OUT_COLOR4(spec, "Spec");
    SOCKET_OUT_COLOR4(shadow, "Shadow");
    SOCKET_OUT_COLOR4(ao, "AO");
    SOCKET_OUT_COLOR4(reflect, "Reflect");
    SOCKET_OUT_COLOR4(refract, "Refract");
    SOCKET_OUT_COLOR4(indirect, "Indirect");
    SOCKET_OUT_FLOAT(indexob, "IndexOB");
    SOCKET_OUT_FLOAT(indexma, "IndexMA");
    SOCKET_OUT_FLOAT(mist, "Mist");
    SOCKET_OUT_COLOR4(emit, "Emit");
    SOCKET_OUT_COLOR4(env, "Env");
    SOCKET_OUT_COLOR4(diffdir, "DiffDir");
    SOCKET_OUT_COLOR4(diffind, "DiffInd");
    SOCKET_OUT_COLOR4(diffcol, "DiffCol");
    SOCKET_OUT_COLOR4(glossdir, "GlossDir");
    SOCKET_OUT_COLOR4(glossind, "GlossInd");
    SOCKET_OUT_COLOR4(glosscol, "GlossCol");
    SOCKET_OUT_COLOR4(transdir, "TransDir");
    SOCKET_OUT_COLOR4(transind, "TransInd");
    SOCKET_OUT_COLOR4(transcol, "TransCol");
    SOCKET_OUT_COLOR4(subsurfacedir, "SubsurfaceDir");
    SOCKET_OUT_COLOR4(subsurfaceind, "SubsurfaceInd");
    SOCKET_OUT_COLOR4(subsurfacecol, "SubsurfaceCol");

    return type;
}



PostprocessImageNode::PostprocessImageNode() : PostprocessNode(node_type)
{
	/* pass */

}

//NodeOperation *PostprocessImageNode::doMultilayerCheck(NodeConverter &converter, RenderLayer *rl, Image *image, ImageUser *user,
//                                            int framenumber, int outputsocketIndex, int passindex, int view, DataType datatype) const
//{
//	PostprocessOutput *outputSocket = this->getOutputSocket(outputsocketIndex);
//	MultilayerBaseOperation *operation = NULL;
//	switch (datatype) {
//		case COM_DT_VALUE:
//			operation = new MultilayerValueOperation(passindex, view);
//			break;
//		case COM_DT_VECTOR:
//			operation = new MultilayerVectorOperation(passindex, view);
//			break;
//		case COM_DT_COLOR:
//			operation = new MultilayerColorOperation(passindex, view);
//			break;
//		default:
//			break;
//	}
//	operation->setImage(image);
//	operation->setRenderLayer(rl);
//	operation->setImageUser(user);
//	operation->setFramenumber(framenumber);
//	
//	converter.addOperation(operation);
//	converter.mapOutputSocket(outputSocket, operation->getOutputSocket());
//	
//	return operation;
//}





void PostprocessImageNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	/// Image output
	PostprocessOutput *outputImage = this->getOutputSocket(0);
	//int framenumber = context.getFramenumber();
	int numberOfOutputs = this->getNumberOfOutputSockets();

	//BKE_image_user_frame_calc(imageuser, context.getFramenumber(), 0);
    if (filename.empty() == true)
    {
        fprintf(stderr, "Image not found: %s.\n", filename.c_str());
        return;
    }
    const PostprocessImageBase* pImage = context.getPostprocess().add_image(filename.string());

	/* force a load, we assume iuser index will be set OK anyway */
//	if (image && image->type == IMA_TYPE_MULTILAYER) {
//		bool is_multilayer_ok = false;
//		ImBuf *ibuf = BKE_image_acquire_ibuf(image, imageuser, NULL);
//		if (image->rr) {
//			RenderLayer *rl = (RenderLayer *)BLI_findlink(&image->rr->layers, imageuser->layer);
//			if (rl) {
//				PostprocessOutput *socket;
//				int index;
//
//				is_multilayer_ok = true;
//
//				for (index = 0; index < numberOfOutputs; index++) {
//					NodeOperation *operation = NULL;
//					socket = this->getOutputSocket(index);
//					bNodeSocket *bnodeSocket = socket->getbNodeSocket();
//					NodeImageLayer *storage = (NodeImageLayer *)bnodeSocket->storage;
//					RenderPass *rpass = (RenderPass *)BLI_findstring(&rl->passes, storage->pass_name, offsetof(RenderPass, name));
//					int view = 0;
//
//					if (STREQ(storage->pass_name, RE_PASSNAME_COMBINED) && STREQ(bnodeSocket->name, "Alpha")) {
//						/* Alpha output is already handled with the associated combined output. */
//						continue;
//					}
//
//					/* returns the image view to use for the current active view */
//					if (BLI_listbase_count_ex(&image->rr->views, 2) > 1) {
//						const int view_image = imageuser->view;
//						const bool is_allview = (view_image == 0); /* if view selected == All (0) */
//
//						if (is_allview) {
//							/* heuristic to match image name with scene names
//							 * check if the view name exists in the image */
//							view = BLI_findstringindex(&image->rr->views, context.getViewName(), offsetof(RenderView, name));
//							if (view == -1) view = 0;
//						}
//						else {
//							view = view_image - 1;
//						}
//					}
//
//					if (rpass) {
//						int passindex = BLI_findindex(&rl->passes, rpass);
//						switch (rpass->channels) {
//							case 1:
//								operation = doMultilayerCheck(converter, rl, image, imageuser, framenumber, index,
//								                              passindex, view, COM_DT_VALUE);
//								break;
//								/* using image operations for both 3 and 4 channels (RGB and RGBA respectively) */
//								/* XXX any way to detect actual vector images? */
//							case 3:
//								operation = doMultilayerCheck(converter, rl, image, imageuser, framenumber, index,
//								                              passindex, view, COM_DT_VECTOR);
//								break;
//							case 4:
//								operation = doMultilayerCheck(converter, rl, image, imageuser, framenumber, index,
//								                              passindex, view, COM_DT_COLOR);
//								break;
//							default:
//								/* dummy operation is added below */
//								break;
//						}
////{{ robobeg : 2017-10-27
//						//if (index == 0 && operation) 
//      //                  {
//						//	converter.addPreview(operation->getOutputSocket());
//						//}
////}} robobeg : 2017-10-27
//						if (STREQ(rpass->name, RE_PASSNAME_COMBINED)) {
//							for (int alphaIndex = 0; alphaIndex < numberOfOutputs; alphaIndex++) {
//								PostprocessOutput *alphaSocket = this->getOutputSocket(alphaIndex);
//								bNodeSocket *bnodeAlphaSocket = alphaSocket->getbNodeSocket();
//								if (!STREQ(bnodeAlphaSocket->name, "Alpha")) {
//									continue;
//								}
//								NodeImageLayer *alphaStorage = (NodeImageLayer *)bnodeSocket->storage;
//								if (!STREQ(alphaStorage->pass_name, RE_PASSNAME_COMBINED)) {
//									continue;
//								}
//								SeparateChannelOperation *separate_operation;
//								separate_operation = new SeparateChannelOperation();
//								separate_operation->setChannel(3);
//								converter.addOperation(separate_operation);
//								converter.addLink(operation->getOutputSocket(), separate_operation->getInputSocket(0));
//								converter.mapOutputSocket(alphaSocket, separate_operation->getOutputSocket());
//								break;
//							}
//						}
//					}
//
//					/* incase we can't load the layer */
//					if (operation == NULL)
//						converter.setInvalidOutput(getOutputSocket(index));
//				}
//			}
//		}
//		BKE_image_release_ibuf(image, ibuf, NULL);
//
//		/* without this, multilayer that fail to load will crash blender [#32490] */
//		if (is_multilayer_ok == false) {
//			for (int i = 0; i < getNumberOfOutputSockets(); ++i)
//				converter.setInvalidOutput(getOutputSocket(i));
//		}
//	}
//	else 
    {
		//if (numberOfOutputs >  0) {
		ImageOperation *operation = new ImageOperation();
		//operation->setImage(image);
		//operation->setImageUser(imageuser);

		//operation->setFramenumber(framenumber);
        operation->setImage(pImage);
		//operation->setRenderData(context.getRenderData());
		//operation->setViewName(context.getViewName());
		converter.addOperation(operation);
			
		if (use_straight_alpha_output)
        {
			NodeOperation *alphaConvertOperation = new ConvertPremulToStraightOperation();
				
			converter.addOperation(alphaConvertOperation);
			converter.mapOutputSocket(outputImage, alphaConvertOperation->getOutputSocket());
			converter.addLink(operation->getOutputSocket(0), alphaConvertOperation->getInputSocket(0));
		}
		else
        {
			converter.mapOutputSocket(outputImage, operation->getOutputSocket());
		}
//{{ robobeg : 2017-10-27			
			//converter.addPreview(operation->getOutputSocket());
//}} robobeg : 2017-10-27			
		//}
		
		if (numberOfOutputs > 1)
        {
			PostprocessOutput *alphaImage = this->getOutputSocket(1);
			ImageAlphaOperation *alphaOperation = new ImageAlphaOperation();
			//alphaOperation->setImage(image);
            alphaOperation->setImage(pImage);
			//alphaOperation->setImageUser(imageuser);
			//alphaOperation->setFramenumber(framenumber);
			//alphaOperation->setRenderData(context.getRenderData());
			//alphaOperation->setViewName(context.getViewName());
			converter.addOperation(alphaOperation);
			
			converter.mapOutputSocket(alphaImage, alphaOperation->getOutputSocket());
		}
		//if (numberOfOutputs > 2) {
		//	PostprocessOutput *depthImage = this->getOutputSocket(2);
		//	ImageDepthOperation *depthOperation = new ImageDepthOperation();
		//	depthOperation->setImage(image);
		//	depthOperation->setImageUser(imageuser);
		//	depthOperation->setFramenumber(framenumber);
		//	depthOperation->setRenderData(context.getRenderData());
		//	depthOperation->setViewName(context.getViewName());
		//	converter.addOperation(depthOperation);
		//	
		//	converter.mapOutputSocket(depthImage, depthOperation->getOutputSocket());
		//}
		//if (numberOfOutputs > 3) {
		//	/* happens when unlinking image datablock from multilayer node */
		//	for (int i = 3; i < numberOfOutputs; i++) {
		//		PostprocessOutput *output = this->getOutputSocket(i);
		//		NodeOperation *operation = NULL;
		//		switch (output->getDataType()) {
		//			case COM_DT_VALUE:
		//			{
		//				SetValueOperation *valueoperation = new SetValueOperation();
		//				valueoperation->setValue(0.0f);
		//				operation = valueoperation;
		//				break;
		//			}
		//			case COM_DT_VECTOR:
		//			{
		//				SetVectorOperation *vectoroperation = new SetVectorOperation();
		//				vectoroperation->setX(0.0f);
		//				vectoroperation->setY(0.0f);
		//				vectoroperation->setW(0.0f);
		//				operation = vectoroperation;
		//				break;
		//			}
		//			case COM_DT_COLOR:
		//			{
		//				SetColorOperation *coloroperation = new SetColorOperation();
		//				coloroperation->setChannel1(0.0f);
		//				coloroperation->setChannel2(0.0f);
		//				coloroperation->setChannel3(0.0f);
		//				coloroperation->setChannel4(0.0f);
		//				operation = coloroperation;
		//				break;
		//			}
		//		}

		//		if (operation) {
		//			/* not supporting multiview for this generic case */
		//			converter.addOperation(operation);
		//			converter.mapOutputSocket(output, operation->getOutputSocket());
		//		}
		//	}
		//}
	}
}


CCL_NAMESPACE_END

