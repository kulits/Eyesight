/*
 * Copyright 2012, Blender Foundation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 * Contributor:
 *		Jeroen Bakker
 *		Monique Dewanchand
 *		Sergey Sharybin
 */

#include "postprocess/postprocess_keyingnode.h"

#include "postprocess/postprocess_postprocess.h"

#include "postprocess/postprocess_keyingoperation.h"
#include "postprocess/postprocess_keyingbluroperation.h"
#include "postprocess/postprocess_keyingdespilloperation.h"
#include "postprocess/postprocess_keyingclipoperation.h"

#include "postprocess/postprocess_mathbaseoperation.h"

#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"

#include "postprocess/postprocess_dilateerodeoperation.h"

#include "postprocess/postprocess_setalphaoperation.h"

#include "postprocess/postprocess_gaussianalphaxbluroperation.h"
#include "postprocess/postprocess_gaussianalphaybluroperation.h"

CCL_NAMESPACE_BEGIN


NODE_DEFINE(PostprocessKeyingNode)
{
    NodeType* type = NodeType::add("pp_keying", create, NodeType::POSTPROCESS);

    SOCKET_FLOAT(screen_balance, "ScreenBalance", 0.5f);
    SOCKET_FLOAT(despill_factor, "DespillFactor", 1.f);
    SOCKET_FLOAT(despill_balance, "DespillBalance", 0.5f);
    SOCKET_INT(edge_kernel_radius, "EdgeKernelRadius", 3);
    SOCKET_FLOAT(edge_kernel_tolerance, "EdgeKernelTolerance", 0.1f);
    SOCKET_FLOAT(clip_black, "ClipBlack", 0.f);
    SOCKET_FLOAT(clip_white, "ClipWhite", 1.f);
    SOCKET_INT(dilate_distance, "DilateDistance", 0);
    SOCKET_INT(feather_distance, "FeatherDistance", 0);
    SOCKET_INT(feather_falloff, "FeatherFalloff", 0);
    SOCKET_INT(blur_pre, "BlurPre", 0);
    SOCKET_INT(blur_post, "BlurPost", 0);


    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));
    SOCKET_IN_FLOAT(distort, "Distort", 0.0f);
    SOCKET_IN_FLOAT(dispersion, "Dispersion", 0.0f);

    SOCKET_IN_COLOR4(image, "Image", make_float4(0.8f, 0.8f, 0.8f, 1.0f));
    SOCKET_IN_COLOR4(key_color, "KeyColor", make_float4(1.0f, 1.0f, 1.0f, 1.0f));
    SOCKET_IN_FLOAT(garbage_matte, "GarbageMatte", 0.0f);
    SOCKET_IN_FLOAT(core_matte, "CoreMatte", 0.0f);

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");
    SOCKET_OUT_FLOAT(edges, "Edges");

    return type;
}


PostprocessKeyingNode::PostprocessKeyingNode() : PostprocessNode(node_type)
{
	/* pass */
}

NodeOperationOutput *PostprocessKeyingNode::setupPreBlur(NodeConverter &converter, PostprocessInput *inputImage, int size) const
{
	ConvertRGBToYCCOperation *convertRGBToYCCOperation = new ConvertRGBToYCCOperation();
	convertRGBToYCCOperation->setMode(0);  /* ITU 601 */
	converter.addOperation(convertRGBToYCCOperation);
	
	converter.mapInputSocket(inputImage, convertRGBToYCCOperation->getInputSocket(0));
	
	CombineChannelsOperation *combineOperation = new CombineChannelsOperation();
	converter.addOperation(combineOperation);

	for (int channel = 0; channel < 4; channel++) {
		SeparateChannelOperation *separateOperation = new SeparateChannelOperation();
		separateOperation->setChannel(channel);
		converter.addOperation(separateOperation);
		
		converter.addLink(convertRGBToYCCOperation->getOutputSocket(0), separateOperation->getInputSocket(0));
		
		if (channel == 0 || channel == 3) {
			converter.addLink(separateOperation->getOutputSocket(0), combineOperation->getInputSocket(channel));
		}
		else {
			KeyingBlurOperation *blurXOperation = new KeyingBlurOperation();
			blurXOperation->setSize(size);
			blurXOperation->setAxis(KeyingBlurOperation::BLUR_AXIS_X);
			converter.addOperation(blurXOperation);
			
			KeyingBlurOperation *blurYOperation = new KeyingBlurOperation();
			blurYOperation->setSize(size);
			blurYOperation->setAxis(KeyingBlurOperation::BLUR_AXIS_Y);
			converter.addOperation(blurYOperation);
			
			converter.addLink(separateOperation->getOutputSocket(), blurXOperation->getInputSocket(0));
			converter.addLink(blurXOperation->getOutputSocket(), blurYOperation->getInputSocket(0));
			converter.addLink(blurYOperation->getOutputSocket(0), combineOperation->getInputSocket(channel));
		}
	}
	
	ConvertYCCToRGBOperation *convertYCCToRGBOperation = new ConvertYCCToRGBOperation();
	convertYCCToRGBOperation->setMode(0);  /* ITU 601 */
	converter.addOperation(convertYCCToRGBOperation);
	
	converter.addLink(combineOperation->getOutputSocket(0), convertYCCToRGBOperation->getInputSocket(0));
	
	return convertYCCToRGBOperation->getOutputSocket(0);
}

NodeOperationOutput *PostprocessKeyingNode::setupPostBlur(NodeConverter &converter, NodeOperationOutput *postBlurInput, int size) const
{
	KeyingBlurOperation *blurXOperation = new KeyingBlurOperation();
	blurXOperation->setSize(size);
	blurXOperation->setAxis(KeyingBlurOperation::BLUR_AXIS_X);
	converter.addOperation(blurXOperation);
	
	KeyingBlurOperation *blurYOperation = new KeyingBlurOperation();
	blurYOperation->setSize(size);
	blurYOperation->setAxis(KeyingBlurOperation::BLUR_AXIS_Y);
	converter.addOperation(blurYOperation);
	
	converter.addLink(postBlurInput, blurXOperation->getInputSocket(0));
	converter.addLink(blurXOperation->getOutputSocket(), blurYOperation->getInputSocket(0));
	
	return blurYOperation->getOutputSocket();
}

NodeOperationOutput *PostprocessKeyingNode::setupDilateErode(NodeConverter &converter, NodeOperationOutput *dilateErodeInput, int distance) const
{
	DilateDistanceOperation *dilateErodeOperation;
	if (distance > 0) {
		dilateErodeOperation = new DilateDistanceOperation();
		dilateErodeOperation->setDistance(distance);
	}
	else {
		dilateErodeOperation = new ErodeDistanceOperation();
		dilateErodeOperation->setDistance(-distance);
	}
	converter.addOperation(dilateErodeOperation);
	
	converter.addLink(dilateErodeInput, dilateErodeOperation->getInputSocket(0));
	
	return dilateErodeOperation->getOutputSocket(0);
}

NodeOperationOutput *PostprocessKeyingNode::setupFeather(NodeConverter &converter, const CompositorContext &context,
                                   NodeOperationOutput *featherInput, int falloff, int distance) const
{
	/* this uses a modified gaussian blur function otherwise its far too slow */
	CompositorQuality quality = context.getQuality();

	/* initialize node data */
	NodeBlurData data;
	memset(&data, 0, sizeof(NodeBlurData));
	data.filtertype = R_FILTER_GAUSS;
	if (distance > 0) {
		data.sizex = data.sizey = distance;
	}
	else {
		data.sizex = data.sizey = -distance;
	}

	GaussianAlphaXBlurOperation *operationx = new GaussianAlphaXBlurOperation();
	operationx->setData(&data);
	operationx->setQuality(quality);
	operationx->setSize(1.0f);
	operationx->setSubtract(distance < 0);
	operationx->setFalloff(falloff);
	converter.addOperation(operationx);
	
	GaussianAlphaYBlurOperation *operationy = new GaussianAlphaYBlurOperation();
	operationy->setData(&data);
	operationy->setQuality(quality);
	operationy->setSize(1.0f);
	operationy->setSubtract(distance < 0);
	operationy->setFalloff(falloff);
	converter.addOperation(operationy);

	converter.addLink(featherInput, operationx->getInputSocket(0));
	converter.addLink(operationx->getOutputSocket(), operationy->getInputSocket(0));

	return operationy->getOutputSocket();
}

NodeOperationOutput *PostprocessKeyingNode::setupDespill(NodeConverter &converter, NodeOperationOutput *despillInput, PostprocessInput *inputScreen,
                                   float factor, float colorBalance) const
{
	KeyingDespillOperation *despillOperation = new KeyingDespillOperation();
	despillOperation->setDespillFactor(factor);
	despillOperation->setColorBalance(colorBalance);
	converter.addOperation(despillOperation);
	
	converter.addLink(despillInput, despillOperation->getInputSocket(0));
	converter.mapInputSocket(inputScreen, despillOperation->getInputSocket(1));
	
	return despillOperation->getOutputSocket(0);
}

NodeOperationOutput *PostprocessKeyingNode::setupClip(NodeConverter &converter, NodeOperationOutput *clipInput, int kernelRadius, float kernelTolerance,
                                float clipBlack, float clipWhite, bool edgeMatte) const
{
	KeyingClipOperation *clipOperation = new KeyingClipOperation();
	clipOperation->setKernelRadius(kernelRadius);
	clipOperation->setKernelTolerance(kernelTolerance);
	clipOperation->setClipBlack(clipBlack);
	clipOperation->setClipWhite(clipWhite);
	clipOperation->setIsEdgeMatte(edgeMatte);
	converter.addOperation(clipOperation);
	
	converter.addLink(clipInput, clipOperation->getInputSocket(0));
	
	return clipOperation->getOutputSocket(0);
}

void PostprocessKeyingNode::convertToOperations(NodeConverter &converter, const CompositorContext &context) const
{
	bNode *editorNode = this->getbNode();


	PostprocessInput *inputImage = this->getInputSocket(0);
	PostprocessInput *inputScreen = this->getInputSocket(1);
	PostprocessInput *inputGarbageMatte = this->getInputSocket(2);
	PostprocessInput *inputCoreMatte = this->getInputSocket(3);
	PostprocessOutput *outputImage = this->getOutputSocket(0);
	PostprocessOutput *outputMatte = this->getOutputSocket(1);
	PostprocessOutput *outputEdges = this->getOutputSocket(2);
	NodeOperationOutput *postprocessedMatte = NULL, *postprocessedImage = NULL, *edgesMatte = NULL;
	
	/* keying operation */
	KeyingOperation *keyingOperation = new KeyingOperation();
	keyingOperation->setScreenBalance(screen_balance);
	converter.addOperation(keyingOperation);
	
	converter.mapInputSocket(inputScreen, keyingOperation->getInputSocket(1));
	
	if (blur_pre) {
		/* chroma preblur operation for input of keying operation  */
		NodeOperationOutput *preBluredImage = setupPreBlur(converter, inputImage, blur_pre);
		converter.addLink(preBluredImage, keyingOperation->getInputSocket(0));
	}
	else {
		converter.mapInputSocket(inputImage, keyingOperation->getInputSocket(0));
	}
	
	postprocessedMatte = keyingOperation->getOutputSocket();
	
	/* black / white clipping */
	if (clip_black > 0.0f || clip_white < 1.0f) {
		postprocessedMatte = setupClip(converter, postprocessedMatte,
		                               edge_kernel_radius, edge_kernel_tolerance,
		                               clip_black, clip_white, false);
	}
	
	/* output edge matte */
	edgesMatte = setupClip(converter, postprocessedMatte,
	                       edge_kernel_radius, edge_kernel_tolerance,
	                       clip_black, clip_white, true);
	
	/* apply garbage matte */
	if (inputGarbageMatte->isLinked()) {
		SetValueOperation *valueOperation = new SetValueOperation();
		valueOperation->setValue(1.0f);
		converter.addOperation(valueOperation);
		
		MathSubtractOperation *subtractOperation = new MathSubtractOperation();
		converter.addOperation(subtractOperation);
		
		MathMinimumOperation *minOperation = new MathMinimumOperation();
		converter.addOperation(minOperation);
		
		converter.addLink(valueOperation->getOutputSocket(), subtractOperation->getInputSocket(0));
		converter.mapInputSocket(inputGarbageMatte, subtractOperation->getInputSocket(1));
		
		converter.addLink(subtractOperation->getOutputSocket(), minOperation->getInputSocket(0));
		converter.addLink(postprocessedMatte, minOperation->getInputSocket(1));
		
		postprocessedMatte = minOperation->getOutputSocket();
	}
	
	/* apply core matte */
	if (inputCoreMatte->isLinked()) {
		MathMaximumOperation *maxOperation = new MathMaximumOperation();
		converter.addOperation(maxOperation);
		
		converter.mapInputSocket(inputCoreMatte, maxOperation->getInputSocket(0));
		converter.addLink(postprocessedMatte, maxOperation->getInputSocket(1));
		
		postprocessedMatte = maxOperation->getOutputSocket();
	}
	
	/* apply blur on matte if needed */
	if (blur_post)
		postprocessedMatte = setupPostBlur(converter, postprocessedMatte, blur_post);

	/* matte dilate/erode */
	if (dilate_distance != 0) {
		postprocessedMatte = setupDilateErode(converter, postprocessedMatte, dilate_distance);
	}

	/* matte feather */
	if (feather_distance != 0) {
		postprocessedMatte = setupFeather(converter, context, postprocessedMatte, feather_falloff,
		                                  feather_distance);
	}

	/* set alpha channel to output image */
	SetAlphaOperation *alphaOperation = new SetAlphaOperation();
	converter.addOperation(alphaOperation);
	
	converter.mapInputSocket(inputImage, alphaOperation->getInputSocket(0));
	converter.addLink(postprocessedMatte, alphaOperation->getInputSocket(1));

	postprocessedImage = alphaOperation->getOutputSocket();

	/* despill output image */
	if (despill_factor > 0.0f) {
		postprocessedImage = setupDespill(converter, postprocessedImage,
		                                  inputScreen,
		                                  despill_factor,
		                                  despill_balance);
	}

	/* connect result to output sockets */
	converter.mapOutputSocket(outputImage, postprocessedImage);
	converter.mapOutputSocket(outputMatte, postprocessedMatte);

	if (edgesMatte)
		converter.mapOutputSocket(outputEdges, edgesMatte);
}

CCL_NAMESPACE_END

