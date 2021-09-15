#ifndef __COLLADA_RNA_INTERNAL_H__
#define __COLLADA_RNA_INTERNAL_H__

//{{ robobeg : 2017-11-16
#include "MEM_guardedalloc.h"
#include "RNA_types.h"
#include "RNA_access.h"
#include "RNA_blender_cpp.h"
#include "RNA_blender.h"
//}} robobeg : 2017-11-16




extern bool             bc_is_output_node(BL::ShaderNode node);
extern BL::ShaderNode   bc_find_output_node(BL::ShaderNodeTree b_ntree);

extern BL::NodeSocket   bc_get_shader_input(BL::ShaderNode node, const char* pszName);
extern BL::ShaderNode   bc_find_prev_node(BL::ShaderNodeTree b_ntree, BL::NodeSocket b_tosocket, StructRNA* type, bool bRecursive = true);

#endif // #ifndef __COLLADA_RNA_INTERNAL_H__