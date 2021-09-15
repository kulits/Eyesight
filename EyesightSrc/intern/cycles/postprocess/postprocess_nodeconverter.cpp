/*
 * Copyright 2013, Blender Foundation.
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
 *		Lukas Toenne
 */

//extern "C" {
//#include "BLI_utildefines.h"
//}
#include "util/util_bli_utildefines.h"

#include "postprocess/postprocess_debug.h"

#include "postprocess/postprocess_nodeoperationbuilder.h"
#include "postprocess/postprocess_nodeoperation.h"
#include "postprocess/postprocess_setvalueoperation.h"
#include "postprocess/postprocess_setvectoroperation.h"
#include "postprocess/postprocess_setcoloroperation.h"
#include "postprocess/postprocess_socketproxyoperation.h"

#include "postprocess/postprocess_nodeconverter.h" /* own include */

CCL_NAMESPACE_BEGIN


NodeConverter::NodeConverter(NodeOperationBuilder *builder) :
    m_builder(builder)
{
}

void NodeConverter::addOperation(NodeOperation *operation)
{
	m_builder->addOperation(operation);
}

void NodeConverter::mapInputSocket(PostprocessInput *node_socket, NodeOperationInput *operation_socket)
{
	m_builder->mapInputSocket(node_socket, operation_socket);
}

void NodeConverter::mapOutputSocket(PostprocessOutput *node_socket, NodeOperationOutput *operation_socket)
{
	m_builder->mapOutputSocket(node_socket, operation_socket);
}

void NodeConverter::addLink(NodeOperationOutput *from, NodeOperationInput *to)
{
	m_builder->addLink(from, to);
}

//{{ robobeg : 2017-10-27
//void NodeConverter::addPreview(NodeOperationOutput *output)
//{
//	m_builder->addPreview(output);
//}
//
//void NodeConverter::addPostprocessInputPreview(PostprocessInput *input)
//{
//	m_builder->addPostprocessInputPreview(input);
//}
//}} robobeg : 2017-10-27

NodeOperation *NodeConverter::setInvalidOutput(PostprocessOutput *output)
{
	/* this is a really bad situation - bring on the pink! - so artists know this is bad */
	const float warning_color[4] = {1.0f, 0.0f, 1.0f, 1.0f};
	
	SetColorOperation *operation = new SetColorOperation();
	operation->setChannels(warning_color);
	
	m_builder->addOperation(operation);
	m_builder->mapOutputSocket(output, operation->getOutputSocket());
	
	return operation;
}

NodeOperationOutput *NodeConverter::addInputProxy(PostprocessInput *input, bool use_conversion)
{
	SocketProxyOperation *proxy = new SocketProxyOperation(input->getSocketDataCategory(), use_conversion);
	m_builder->addOperation(proxy);
	
	m_builder->mapInputSocket(input, proxy->getInputSocket(0));
	
	return proxy->getOutputSocket();
}

NodeOperationInput *NodeConverter::addOutputProxy(PostprocessOutput *output, bool use_conversion)
{
	SocketProxyOperation *proxy = new SocketProxyOperation(output->getSocketDataCategory(), use_conversion);
	m_builder->addOperation(proxy);
	
	m_builder->mapOutputSocket(output, proxy->getOutputSocket());
	
	return proxy->getInputSocket(0);
}

void NodeConverter::addInputValue(NodeOperationInput *input, float value)
{
	SetValueOperation *operation = new SetValueOperation();
	operation->setValue(value);
	
	m_builder->addOperation(operation);
	m_builder->addLink(operation->getOutputSocket(), input);
}

void NodeConverter::addInputColor(NodeOperationInput *input, const float value[4])
{
	SetColorOperation *operation = new SetColorOperation();
	operation->setChannels(value);
	
	m_builder->addOperation(operation);
	m_builder->addLink(operation->getOutputSocket(), input);
}

void NodeConverter::addInputVector(NodeOperationInput *input, const float value[3])
{
	SetVectorOperation *operation = new SetVectorOperation();
	operation->setVector(value);
	
	m_builder->addOperation(operation);
	m_builder->addLink(operation->getOutputSocket(), input);
}

void NodeConverter::addOutputValue(PostprocessOutput *output, float value)
{
	SetValueOperation *operation = new SetValueOperation();
	operation->setValue(value);
	
	m_builder->addOperation(operation);
	m_builder->mapOutputSocket(output, operation->getOutputSocket());
}

void NodeConverter::addOutputColor(PostprocessOutput *output, const float value[4])
{
	SetColorOperation *operation = new SetColorOperation();
	operation->setChannels(value);
	
	m_builder->addOperation(operation);
	m_builder->mapOutputSocket(output, operation->getOutputSocket());
}

void NodeConverter::addOutputVector(PostprocessOutput *output, const float value[3])
{
	SetVectorOperation *operation = new SetVectorOperation();
	operation->setVector(value);
	
	m_builder->addOperation(operation);
	m_builder->mapOutputSocket(output, operation->getOutputSocket());
}
//{{ robobeg : 2017-10-27
//void NodeConverter::registerViewer(ViewerOperation *viewer)
//{
//	m_builder->registerViewer(viewer);
//}
//
//ViewerOperation *NodeConverter::active_viewer() const
//{
//	return m_builder->active_viewer();
//}
//}} robobeg : 2017-10-27
CCL_NAMESPACE_END

