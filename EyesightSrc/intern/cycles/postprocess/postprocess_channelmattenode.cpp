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
 *		Dalai Felinto
 */

;






#include "postprocess/postprocess_channelmattenode.h"
//#include "bke_node.h"
#include "postprocess/postprocess_channelmatteoperation.h"
#include "postprocess/postprocess_convertoperation.h"
#include "postprocess/postprocess_setalphaoperation.h"
CCL_NAMESPACE_BEGIN

NODE_DEFINE(PostprocessChannelMatteNode)
{
    NodeType* type = NodeType::add("pp_channel_matte", create, NodeType::POSTPROCESS);

    /* data structs, for node->storage */
    static NodeEnum color_space_enum;
    color_space_enum.insert("rgb", CMP_NODE_CHANNEL_MATTE_CS_RGB);
    color_space_enum.insert("hsv", CMP_NODE_CHANNEL_MATTE_CS_HSV);
    color_space_enum.insert("yuv", CMP_NODE_CHANNEL_MATTE_CS_YUV);
    color_space_enum.insert("YCbCr", CMP_NODE_CHANNEL_MATTE_CS_YCC);
    SOCKET_ENUM(color_space, "ColorSpace", color_space_enum, CMP_NODE_CHANNEL_MATTE_CS_RGB);

    static NodeEnum channel_rgb_enum;
    channel_rgb_enum.insert("r", CHANNEL_RGB_R);
    channel_rgb_enum.insert("g", CHANNEL_RGB_G);
    channel_rgb_enum.insert("b", CHANNEL_RGB_B);
    SOCKET_ENUM(matte_channel, "MatteChannel", channel_rgb_enum, CHANNEL_RGB_G);

    static NodeEnum algorithm_enum;
    algorithm_enum.insert("single", CHANNEL_LIMIT_SINGLE);
    algorithm_enum.insert("max", CHANNEL_LIMIT_MAX);
    SOCKET_ENUM(limit_method, "LimitMethod", algorithm_enum, CHANNEL_LIMIT_MAX);

    SOCKET_ENUM(limit_channel, "LimitChannel", channel_rgb_enum, CHANNEL_RGB_R);

    SOCKET_FLOAT(limit_max, "LimitMax", 1.0f);
    SOCKET_FLOAT(limit_min, "LimitMin", 0.f);


    SOCKET_IN_COLOR4(image, "Image", make_float4(1, 1, 1, 1));

    SOCKET_OUT_COLOR4(image, "Image");
    SOCKET_OUT_FLOAT(matte, "Matte");

    return type;
}




PostprocessChannelMatteNode::PostprocessChannelMatteNode() : PostprocessNode(node_type)
{
	/* pass */

    color_space = CMP_NODE_CHANNEL_MATTE_CS_RGB;
    matte_channel = CHANNEL_RGB_G;
    limit_method = CHANNEL_LIMIT_MAX;
    limit_channel = CHANNEL_RGB_R;
    limit_max = 1.f;
    limit_min = 0.f;

    image = make_float4(1, 1, 1, 1);

}


void PostprocessChannelMatteNode::convertToOperations(NodeConverter &converter, const CompositorContext &/*context*/) const
{

	PostprocessInput *inputSocketImage = this->getInputSocket(0);
	PostprocessOutput *outputSocketImage = this->getOutputSocket(0);
	PostprocessOutput *outputSocketMatte = this->getOutputSocket(1);

	NodeOperation *convert = NULL, *inv_convert = NULL;
	/* colorspace */
    switch (color_space)
    {
		case CMP_NODE_CHANNEL_MATTE_CS_RGB:
			break;
		case CMP_NODE_CHANNEL_MATTE_CS_HSV: /* HSV */
			convert = new ConvertRGBToHSVOperation();
			inv_convert = new ConvertHSVToRGBOperation();
			break;
		case CMP_NODE_CHANNEL_MATTE_CS_YUV: /* YUV */
			convert = new ConvertRGBToYUVOperation();
			inv_convert = new ConvertYUVToRGBOperation();
			break;
		case CMP_NODE_CHANNEL_MATTE_CS_YCC: /* YCC */
			convert = new ConvertRGBToYCCOperation();
			((ConvertRGBToYCCOperation *)convert)->setMode(0); /* BLI_YCC_ITU_BT601 */
			inv_convert = new ConvertYCCToRGBOperation();
			((ConvertYCCToRGBOperation *)inv_convert)->setMode(0); /* BLI_YCC_ITU_BT601 */
			break;
		default:
			break;
	}

    NodeChroma data;
    data.algorithm = (short)limit_method;
    data.channel = (short)limit_channel;
    data.t1 = limit_max;
    data.t2 = limit_min;

	ChannelMatteOperation *operation = new ChannelMatteOperation();
	/* pass the ui properties to the operation */
    operation->setSettings(data, matte_channel);
	converter.addOperation(operation);

	SetAlphaOperation *operationAlpha = new SetAlphaOperation();
	converter.addOperation(operationAlpha);

	if (convert != NULL) {
		converter.addOperation(convert);

		converter.mapInputSocket(inputSocketImage, convert->getInputSocket(0));
		converter.addLink(convert->getOutputSocket(), operation->getInputSocket(0));
		converter.addLink(convert->getOutputSocket(), operationAlpha->getInputSocket(0));
	}
	else {
		converter.mapInputSocket(inputSocketImage, operation->getInputSocket(0));
		converter.mapInputSocket(inputSocketImage, operationAlpha->getInputSocket(0));
	}

	converter.mapOutputSocket(outputSocketMatte, operation->getOutputSocket(0));
	converter.addLink(operation->getOutputSocket(), operationAlpha->getInputSocket(1));

	if (inv_convert != NULL) {
		converter.addOperation(inv_convert);
		converter.addLink(operationAlpha->getOutputSocket(0), inv_convert->getInputSocket(0));
		converter.mapOutputSocket(outputSocketImage, inv_convert->getOutputSocket());
//{{ robobeg : 2017-10-27
		//converter.addPreview(inv_convert->getOutputSocket());
//}} robobeg : 2017-10-27
	}
	else {
		converter.mapOutputSocket(outputSocketImage, operationAlpha->getOutputSocket());
//{{ robobeg : 2017-10-27
		//converter.addPreview(operationAlpha->getOutputSocket());
//}} robobeg : 2017-10-27
	}
}

CCL_NAMESPACE_END

