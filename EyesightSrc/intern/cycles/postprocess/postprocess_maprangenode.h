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
 *		Daniel Salazar
 */

#ifndef __COM_MAPRANGENODE_H__
#define __COM_MAPRANGENODE_H__

#include "postprocess/postprocess_node.h"
//#include "DNA_node_types.h"


CCL_NAMESPACE_BEGIN

/**
 * @brief MapRangeNode
 * @ingroup Node
 */
class PostprocessMapRangeNode : public PostprocessNode
{
public:

    POSTPROCESS_NODE_CLASS(PostprocessMapRangeNode);

private:

    bool        use_clamp;

    float       value;
    float       from_min;
    float       from_max;
    float       to_min;
    float       to_max;
};

CCL_NAMESPACE_END
#endif  /* __COM_MAPRANGENODE_H__ */
