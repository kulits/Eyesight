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

#ifndef _POSTPROCESS_PostprocessGraph_h
#define _POSTPROCESS_PostprocessGraph_h

#include <map>
#include <set>
//#include <vector>
#include "util/util_xml.h"
#include "util/util_vector.h"

#include "postprocess/postprocess_node.h"


//extern "C" {
//#include "DNA_node_types.h"
//}

//#ifdef WITH_CXX_GUARDEDALLOC
//#  include "MEM_guardedalloc.h"
//#endif

CCL_NAMESPACE_BEGIN


class CompositorContext;
class PostprocessNode;
class PostprocessInput;
class PostprocessOutput;

/** Internal representation of DNA node data.
 *  This structure is converted into operations by \a NodeCompiler.
 */
class PostprocessGraph 
{
public:
	class Link {
	private:
		PostprocessOutput *m_from;
		PostprocessInput *m_to;
		
	public:
		Link(PostprocessOutput *from, PostprocessInput *to) :
		    m_from(from),
		    m_to(to)
		{}
		
		PostprocessOutput *getFromSocket() const { return m_from; }
		PostprocessInput *getToSocket() const { return m_to; }
	};
	
	typedef vector<PostprocessNode *> Nodes;
	typedef Nodes::iterator NodeIterator;
	typedef std::vector<Link> Links;
	
private:
	Nodes m_nodes;
	Links m_links;
    size_t m_num_node_ids;
	
public:
	PostprocessGraph();
	~PostprocessGraph();
	
	const Nodes &nodes() const { return m_nodes; }
	const Links &links() const { return m_links; }
	
	//void from_bNodeTree(const CompositorContext &context, bNodeTree *tree);
    void from_bNodeTree(const CompositorContext &context, pugi::xml_node tree);
	
protected:

//{{ robobeg : 2017-10-30
    void    clear_nodes();
//}} robobeg : 2017-10-30

public:

	//typedef std::pair<NodeIterator, NodeIterator> NodeRange;
	//typedef std::vector<PostprocessInput *> PostprocessInputs;
	
	//static bNodeSocket *find_b_node_input(bNode *b_node, const char *identifier);
	//static bNodeSocket *find_b_node_output(bNode *b_node, const char *identifier);
	
//{{ robobeg : 2017-10-29
	//void add_node(Node *node, bNodeTree *b_ntree, bNodeInstanceKey key, bool is_active_group);
    void add_node(PostprocessNode *node);
//}} robobeg : 2017-10-29
	void add_link(PostprocessOutput *fromSocket, PostprocessInput *toSocket);
	
	//void add_bNodeTree(const CompositorContext &context, int nodes_start, bNodeTree *tree, bNodeInstanceKey parent_key);
	//
	//void add_bNode(const CompositorContext &context, bNodeTree *b_ntree, bNode *b_node, bNodeInstanceKey key, bool is_active_group);
	
	//PostprocessInputs find_inputs(const NodeRange &node_range, bNodeSocket *b_socket);
	//PostprocessOutput *find_output(const NodeRange &node_range, bNodeSocket *b_socket);
	//void add_bNodeLink(const NodeRange &node_range, bNodeLink *bNodeLink);
	
	/* **** Special proxy node type conversions **** */
	/* These nodes are not represented in the node graph themselves,
	 * but converted into a number of proxy links
	 */
	
	//void add_proxies_mute(bNodeTree *b_ntree, bNode *b_node, bNodeInstanceKey key, bool is_active_group);
	//void add_proxies_skip(bNodeTree *b_ntree, bNode *b_node, bNodeInstanceKey key, bool is_active_group);
	//
	//void add_proxies_group_inputs(bNode *b_node, bNode *b_node_io);
	//void add_proxies_group_outputs(bNode *b_node, bNode *b_node_io, bool use_buffer);
	//void add_proxies_group(const CompositorContext &context, bNode *b_node, bNodeInstanceKey key);

	//void add_proxies_reroute(bNodeTree *b_ntree, bNode *b_node, bNodeInstanceKey key, bool is_active_group);
	
//#ifdef WITH_CXX_GUARDEDALLOC
//	MEM_CXX_CLASS_ALLOC_FUNCS("COM:PostprocessGraph")
//#endif
};

CCL_NAMESPACE_END
#endif /* _COM_PostprocessGraph_h */
