/*
 * Copyright 2011-2016 Blender Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "graph/node_xml.h"

#include "util/util_foreach.h"
#include "util/util_string.h"
#include "util/util_transform.h"

CCL_NAMESPACE_BEGIN

bool xml_read_boolean(const char *value)
{
//{{ robobeg: 2018-05-10
    //return string_iequals(value, "true") || (atoi(value) != 0);
    return string_iequals(value, "true") || ((float) atof(value) >= 0.5f );
//}} robobeg: 2018-05-10
}

const char *xml_write_boolean(bool value)
{
    return (value) ? "true" : "false";
}


//{{ robobeg : 2017-11-14
pugi::xml_node xml_find_first_child(pugi::xml_node node, const char* name)
{
    if (name == nullptr || name[0] == 0)
        return node.first_child();
    for (pugi::xml_node subnode = node.first_child(); subnode; subnode = subnode.next_sibling())
    {
        if (string_iequals(subnode.name(), name))
            return subnode;
    }
    return pugi::xml_node();
}


pugi::xml_node xml_find_next_sibling(pugi::xml_node node, const char* name)
{
    if (name == nullptr || name[0] == 0)
        return node.next_sibling();
    for (pugi::xml_node subnode = node.next_sibling(); subnode; subnode = subnode.next_sibling())
    {
        if (string_iequals(subnode.name(), name))
            return subnode;
    }
    return pugi::xml_node();
}
//}} robobeg : 2017-11-14

//{{ robobeg : 2017-10-10
//void xml_read_node(XMLReader& reader, Node *node, pugi::xml_node pugi::xml_node)
bool xml_read_node(Node *node, pugi::xml_node xmlnode )
//}} robobeg : 2017-10-10
{
//{{ robobeg: 2018-07-27
    //bool bHasAttrib = false;
    //if (bSkipName == false && bIncrementalUpdate == false )
    //{
    //    if (pugi::xml_attribute name_attr = xmlnode.attribute("name"))
	   // {
		  //  node->name = ustring(name_attr.value());
		  //  bHasAttrib = true;
	   // }
    //}
    if (pugi::xml_attribute name_attr = xmlnode.attribute("name"))
        node->name = ustring(name_attr.value());
//}} robobeg: 2018-07-27
    std::map<ustring, pugi::xml_node> mapInput;
    for (pugi::xml_node subnode = xml_find_first_child(xmlnode, "input"); subnode; subnode = xml_find_next_sibling(subnode, "input"))
    {
        pugi::xml_attribute name = subnode.attribute("name");
        if (!name)
            continue;
        ustring ustrName(name.value());
        mapInput.emplace(ustrName, subnode);
    }

	foreach(const SocketType& socket, node->type->inputs)
    {
		if(socket.type == SocketType::CLOSURE || socket.type == SocketType::UNDEFINED) {
			continue;
		}
		if(socket.flags & SocketType::INTERNAL)
        {
			continue;
		}
        ustring ustrValue;
        bool bAssigned = false;

        if (pugi::xml_attribute attr = xmlnode.attribute(socket.name.c_str()))
        {
            ustrValue.assign(attr.value());
            bAssigned = true;
		}
        else if (socket.flags & SocketType::LINKABLE)
        {
            auto iter = mapInput.find(socket.ui_name);
            if (iter != mapInput.end())
            {
                if ( pugi::xml_attribute value = iter->second.attribute("value") )
                {
                    ustrValue.assign(value.value());
                    bAssigned = true;
                }
            }
        }
        if (bAssigned == false)
            continue;


        switch (socket.type)
        {
//{{ robobeg: 2018-07-27
        //case SocketType::NODE:
        //    {
        //        map<ustring, Node*>::iterator it = reader.node_map.find(ustrValue);
        //        if (it != reader.node_map.end())
        //        {
        //            Node *value_node = it->second;
        //            if (value_node->type == *(socket.node_type))
        //                node->set(socket, it->second);
        //        }
        //    }
        //    break;
        //case SocketType::NODE_ARRAY:
        //    {
        //        vector<string> tokens;
        //        string_split(tokens, ustrValue.c_str());

        //        array<Node*> value;
        //        value.resize(tokens.size());
        //        for (size_t i = 0; i < value.size(); i++)
        //        {
        //            map<ustring, Node*>::iterator it = reader.node_map.find(ustring(tokens[i]));
        //            if (it != reader.node_map.end())
        //            {
        //                Node *value_node = it->second;
        //                value[i] = (value_node->type == *(socket.node_type)) ? value_node : NULL;
        //            }
        //            else
        //            {
        //                value[i] = NULL;
        //            }
        //        }
        //        node->set(socket, value);
        //    }
        //    break;
        case SocketType::NODE:
        case SocketType::NODE_ARRAY:
            assert(0);
            fprintf(stderr, "reading NODE or NODE_ARRAY type value/input '%s' is not supported.\n", node->name.c_str());
            break;
//}} robobeg: 2018-07-27
        default:
            node->set_general(socket, ustrValue.c_str());
        }
	}

//{{ robobeg : 2017-10-10

	//if (node->name)
	//	reader.node_map[node->name] = node;
//{{ robobeg: 2018-07-27
 //   if (bHasAttrib == true && node->name.empty() == false)
	//{
	//	auto iter = reader.node_map.find(node->name);
	//	if (iter != reader.node_map.end())
	//	{
	//		fprintf(stderr, "The node name '%s' is duplicated in this scope.\n", node->name.c_str());
	//		return false;
	//	}
	//	reader.node_map[node->name] = node;
	//}
//}} robobeg: 2018-07-27

	return true;
//}} robobeg : 2017-10-10
}

pugi::xml_node xml_write_node(Node *node, pugi::xml_node xml_root)
{
	pugi::xml_node xmlnode = xml_root.append_child(node->type->name.c_str());

	xmlnode.append_attribute("name") = node->name.c_str();

	foreach(const SocketType& socket, node->type->inputs) {
		if(socket.type == SocketType::CLOSURE || socket.type == SocketType::UNDEFINED) {
			continue;
		}
		if(socket.flags & SocketType::INTERNAL) {
			continue;
		}
		if(node->has_default_value(socket)) {
			continue;
		}

		pugi::xml_attribute attr = xmlnode.append_attribute(socket.name.c_str());

		switch(socket.type)
		{
			case SocketType::BOOLEAN:
			{
				attr = xml_write_boolean(node->get_bool(socket));
				break;
			}
			case SocketType::BOOLEAN_ARRAY:
			{
				std::stringstream ss;
				const array<bool>& value = node->get_bool_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << xml_write_boolean(value[i]);
					if(i != value.size() - 1)
						ss << " ";
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::FLOAT:
			{
				attr = (double)node->get_float(socket);
				break;
			}
			case SocketType::FLOAT_ARRAY:
			{
				std::stringstream ss;
				const array<float>& value = node->get_float_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << value[i];
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::INT:
			{
				attr = node->get_int(socket);
				break;
			}
			case SocketType::UINT:
			{
				attr = node->get_uint(socket);
				break;
			}
			case SocketType::INT_ARRAY:
			{
				std::stringstream ss;
				const array<int>& value = node->get_int_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << value[i];
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::COLOR:
			case SocketType::VECTOR:
			case SocketType::POINT:
			case SocketType::NORMAL:
			{
				float3 value = node->get_float3(socket);
				attr = string_printf("%g %g %g", (double)value.x, (double)value.y, (double)value.z).c_str();
				break;
			}
//{{ robobeg : 2017-11-13
            case SocketType::COLOR4:
            {
                float4 value = node->get_float4(socket);
                attr = string_printf("%g %g %g %g", (double)value.x, (double)value.y, (double)value.z, (double)value.w).c_str();
                break;
            }
            case SocketType::COLOR4_ARRAY:
            {
                std::stringstream ss;
                const array<float4>& value = node->get_float4_array(socket);
                for (size_t i = 0; i < value.size(); i++) {
                    ss << string_printf("%g %g %g %g", (double)value[i].x, (double)value[i].y, (double)value[i].z, (double)value[i].w);
                    if (i != value.size() - 1) {
                        ss << " ";
                    }
                }
                attr = ss.str().c_str();
                break;
            }
//}} robobeg : 2017-11-13
			case SocketType::COLOR_ARRAY:
			case SocketType::VECTOR_ARRAY:
			case SocketType::POINT_ARRAY:
			case SocketType::NORMAL_ARRAY:
			{
				std::stringstream ss;
				const array<float3>& value = node->get_float3_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << string_printf("%g %g %g", (double)value[i].x, (double)value[i].y, (double)value[i].z);
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::POINT2:
			{
				float2 value = node->get_float2(socket);
				attr = string_printf("%g %g", (double)value.x, (double)value.y).c_str();
				break;
			}
			case SocketType::POINT2_ARRAY:
			{
				std::stringstream ss;
				const array<float2>& value = node->get_float2_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << string_printf("%g %g", (double)value[i].x, (double)value[i].y);
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::STRING:
			case SocketType::ENUM:
			{
				attr = node->get_string(socket).c_str();
				break;
			}
			case SocketType::STRING_ARRAY:
			{
				std::stringstream ss;
				const array<ustring>& value = node->get_string_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					ss << value[i];
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::TRANSFORM:
			{
				Transform tfm = node->get_transform(socket);
				std::stringstream ss;
				for(int i = 0; i < 3; i++) {
					ss << string_printf("%g %g %g %g ", (double)tfm[i][0], (double)tfm[i][1], (double)tfm[i][2], (double)tfm[i][3]);
				}
				ss << string_printf("%g %g %g %g", 0.0, 0.0, 0.0, 1.0);
				attr = ss.str().c_str();
				break;
			}
			case SocketType::TRANSFORM_ARRAY:
			{
				std::stringstream ss;
				const array<Transform>& value = node->get_transform_array(socket);
				for(size_t j = 0; j < value.size(); j++) {
					const Transform& tfm = value[j];

					for(int i = 0; i < 3; i++) {
						ss << string_printf("%g %g %g %g ", (double)tfm[i][0], (double)tfm[i][1], (double)tfm[i][2], (double)tfm[i][3]);
					}
					ss << string_printf("%g %g %g %g", 0.0, 0.0, 0.0, 1.0);
					if(j != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
			case SocketType::NODE:
			{
				Node *value = node->get_node(socket);
				if(value) {
					attr = value->name.c_str();
				}
				break;
			}
			case SocketType::NODE_ARRAY:
			{
				std::stringstream ss;
				const array<Node*>& value = node->get_node_array(socket);
				for(size_t i = 0; i < value.size(); i++) {
					if(value[i]) {
						ss << value[i]->name.c_str();
					}
					if(i != value.size() - 1) {
						ss << " ";
					}
				}
				attr = ss.str().c_str();
				break;
			}
            default:
			case SocketType::CLOSURE:
			case SocketType::UNDEFINED:
				break;
		}
	}

	return xmlnode;
}

CCL_NAMESPACE_END

