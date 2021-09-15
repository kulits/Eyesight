/*
 * ***** BEGIN GPL LICENSE BLOCK *****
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
 * The Original Code is Copyright (C) 2005 Blender Foundation.
 * All rights reserved.
 *
 * The Original Code is: all of this file.
 *
 * Contributor(s): none yet.
 *
 * ***** END GPL LICENSE BLOCK *****
 */

 //{{ 20180314, azureheaven, SWITCH NODES

#include "../node_shader_util.h"

/* **************** Blackbody ******************** */
static bNodeSocketTemplate sh_node_switch_closure_in[] = {
	{ SOCK_SHADER,1, N_("Shader")},
	{ SOCK_SHADER,1, N_("Shader")},
	{	-1, 0, ""	}
};

static bNodeSocketTemplate sh_node_switch_closure_out[] = {
	{ SOCK_SHADER, 0, N_("Shader")},
	{	-1, 0, ""	}
};

/* node type definition */
void register_node_type_sh_switch_closure(void)
{
	static bNodeType ntype;

	sh_node_type_base(&ntype, SH_NODE_SWITCH_CLOSURE, "Switch Closure", NODE_CLASS_CONVERTOR, 0);
	node_type_compatibility(&ntype, NODE_NEW_SHADING);
	node_type_socket_templates(&ntype, sh_node_switch_closure_in, sh_node_switch_closure_out);
	node_type_init(&ntype, NULL);
	node_type_storage(&ntype, "", NULL, NULL);

	nodeRegisterType(&ntype);
}

//}} 20180314, azureheaven, SWITCH NODES