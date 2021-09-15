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

#pragma once

#include "graph/node.h"

#include "util/util_map.h"
#include "util/util_string.h"
#include "util/util_xml.h"

CCL_NAMESPACE_BEGIN

//{{ robobeg: 2018-07-27
//struct XMLReader {
//	map<ustring, Node*> node_map;
//};
//}} 

//{{ robobeg : 2017-10-10

bool xml_read_boolean(const char *value);
const char *xml_write_boolean(bool value);

template<int VECTOR_SIZE, typename T>
void xml_read_int_array(T& value, pugi::xml_attribute attr)
{
    vector<string> tokens;
    string_split(tokens, attr.value());

    if (tokens.size() % VECTOR_SIZE != 0) {
        return;
    }

    value.resize(tokens.size() / VECTOR_SIZE);
    for (size_t i = 0; i < value.size(); i++) {
        int *value_int = (int*)&value[i];

        for (size_t j = 0; j < VECTOR_SIZE; j++)
            value_int[j] = atoi(tokens[i * VECTOR_SIZE + j].c_str());
    }
}

template<int VECTOR_SIZE, typename T>
void xml_read_int_array(T& value, const char* attrValue)
{
    vector<string> tokens;
    string_split(tokens, attrValue);

    if (tokens.size() % VECTOR_SIZE != 0) {
        return;
    }

    value.resize(tokens.size() / VECTOR_SIZE);
    for (size_t i = 0; i < value.size(); i++) {
        int *value_int = (int*)&value[i];

        for (size_t j = 0; j < VECTOR_SIZE; j++)
            value_int[j] = atoi(tokens[i * VECTOR_SIZE + j].c_str());
    }
}


template<int VECTOR_SIZE, typename T>
void xml_read_float_array(T& value, pugi::xml_attribute attr)
{
    vector<string> tokens;
    string_split(tokens, attr.value());

    if (tokens.size() % VECTOR_SIZE != 0) {
        return;
    }

    value.resize(tokens.size() / VECTOR_SIZE);
    for (size_t i = 0; i < value.size(); i++) {
        float *value_float = (float*)&value[i];

        for (size_t j = 0; j < VECTOR_SIZE; j++)
            value_float[j] = (float)atof(tokens[i * VECTOR_SIZE + j].c_str());
    }
}

template<int VECTOR_SIZE, typename T>
void xml_read_float_array(T& value, const char* attrValue)
{
    vector<string> tokens;
    string_split(tokens, attrValue);

    if (tokens.size() % VECTOR_SIZE != 0) {
        return;
    }

    value.resize(tokens.size() / VECTOR_SIZE);
    for (size_t i = 0; i < value.size(); i++) {
        float *value_float = (float*)&value[i];

        for (size_t j = 0; j < VECTOR_SIZE; j++)
            value_float[j] = (float)atof(tokens[i * VECTOR_SIZE + j].c_str());
    }
}

//void xml_read_node(XMLReader& reader, Node *node, pugi::xml_node xml_node);
bool xml_read_node(Node *node, pugi::xml_node xmlnode);


pugi::xml_node xml_find_first_child(pugi::xml_node node, const char* name);
pugi::xml_node xml_find_next_sibling(pugi::xml_node node, const char* name);
//}} robobeg : 2017-10-10

pugi::xml_node xml_write_node(Node *node, pugi::xml_node xml_root);



CCL_NAMESPACE_END

