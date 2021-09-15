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

 //{{ 20180123, azureheaven, UV DEGRADATION

#include "../node_shader_util.h"

/* **************** Blackbody ******************** */
static bNodeSocketTemplate sh_node_uv_degradation_in[] = {
	{ SOCK_RGBA, 1, N_("FromColor"),		0.5f, 0.5f, 0.5f, 1.0f },
	{ SOCK_RGBA, 1, N_("ToColor"),			0.5f, 0.5f, 0.5f, 1.0f },
	{ SOCK_INT,  1, N_("Levels"),			4, 0, 0, 0, 1, 10 },
	{ SOCK_FLOAT,1, N_("MinColorRatio"),	0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
	{ SOCK_FLOAT,1, N_("MaxColorRatio"),	0.3f, 0.0f, 0.0f, 0.0f, 0.01f, 1.0f },
	{ SOCK_FLOAT,1, N_("MinRoughness"),		0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
	{ SOCK_FLOAT,1, N_("MaxRoughness"),		1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
	{ SOCK_FLOAT,1, N_("Strength"),			1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f },
//{{ robobeg: 2018-06-21
    { SOCK_BOOLEAN, 1, N_("enable"), 0, 0, 0, 0, 0, 1 },
//}} robobeg: 2018-06-21
	{	-1, 0, ""	}
};

static bNodeSocketTemplate sh_node_uv_degradation_out[] = {
	{	SOCK_RGBA, 0, N_("OutColor")},
	{	SOCK_FLOAT, 0, N_("OutRoughness")},
	{	-1, 0, ""	}
};

/* node type definition */
void register_node_type_sh_uv_degradation(void)
{
	static bNodeType ntype;

	sh_node_type_base(&ntype, SH_NODE_UV_DEGRADATION, "UV Degradation", NODE_CLASS_OP_COLOR, 0);
	node_type_compatibility(&ntype, NODE_NEW_SHADING);
	node_type_socket_templates(&ntype, sh_node_uv_degradation_in, sh_node_uv_degradation_out);
	node_type_init(&ntype, NULL);
	node_type_storage(&ntype, "", NULL, NULL);

	nodeRegisterType(&ntype);
}

//}} 20180123, azureheaven, UV DEGRADATION