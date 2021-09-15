#include "collada_RNA_utils.h"


bool bc_is_output_node(BL::ShaderNode b_node)
{
    return (b_node.is_a(&RNA_ShaderNodeOutputMaterial)
        || b_node.is_a(&RNA_ShaderNodeOutputWorld)
        || b_node.is_a(&RNA_ShaderNodeOutputLamp));
}


BL::ShaderNode bc_find_output_node(BL::ShaderNodeTree b_ntree)
{
    if (!b_ntree)
        return BL::ShaderNode(PointerRNA());;
    BL::ShaderNodeTree::nodes_iterator b_node;
    for (b_ntree.nodes.begin(b_node); b_node != b_ntree.nodes.end(); ++b_node)
    {
        BL::ShaderNode b_shader_node(*b_node);
        if (bc_is_output_node(b_shader_node))
            return b_shader_node;
    }
    return BL::ShaderNode(PointerRNA());
}


BL::NodeSocket   bc_get_shader_input(BL::ShaderNode node, const char* pszName)
{
    if (!node)
        return BL::NodeSocket(PointerRNA());
    if (pszName == nullptr || pszName[0] == 0)
        return BL::NodeSocket(PointerRNA());
    BL::Node::inputs_iterator b_input;
    for (node.inputs.begin(b_input); b_input != node.inputs.end(); ++b_input)
    {
        if (b_input->name() == pszName)
        {
            return BL::NodeSocket(*b_input);
        }
    }
    return BL::NodeSocket(PointerRNA());
}


BL::ShaderNode   bc_find_prev_node(BL::ShaderNodeTree b_ntree, BL::NodeSocket b_tosocket, StructRNA* type, bool bRecursive )
{
    if (!b_ntree || !b_tosocket)
        return BL::ShaderNode(PointerRNA());

    BL::NodeTree::links_iterator b_link;
    for (b_ntree.links.begin(b_link); b_link != b_ntree.links.end(); ++b_link)
    {
        /* Ignore invalid links to avoid unwanted cycles created in graph. */
        if (!b_link->is_valid())
        {
            continue;
        }
        /* get blender link data */
        if (b_link->to_socket().ptr.data == b_tosocket.ptr.data)
        {
            BL::ShaderNode b_fromnode(b_link->from_node());
            if (type == nullptr || b_fromnode.is_a(type) )
            {
                return b_fromnode;
            }
            if (bRecursive == true )
            {
                BL::Node::inputs_iterator b_input;
                for (b_fromnode.inputs.begin(b_input); b_input != b_fromnode.inputs.end(); ++b_input)
                {
                    BL::ShaderNode b_found(bc_find_prev_node(b_ntree, BL::NodeSocket(*b_input), type, bRecursive));
                    if (b_found)
                        return b_found;
                }
            }
        }
    }
    return BL::ShaderNode(PointerRNA());
}