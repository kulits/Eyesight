
#ifndef __COLLADA_UTILS_H__
#define __COLLADA_UTILS_H__

#include <string>
#include <vector>
#include <map>

#include "COLLADAFWMesh.h"
#include "COLLADAFWGeometry.h"

CCL_NAMESPACE_BEGIN

typedef std::map<COLLADAFW::TextureMapId, std::vector<std::string> > TexIndexTextureArrayMap;

extern std::string bc_replace_string(std::string data, const std::string& pattern, const std::string& replacement);
extern std::string bc_url_encode(std::string data);
const char *bc_primTypeToStr(COLLADAFW::MeshPrimitive::PrimitiveType type);
const char *bc_geomTypeToStr(COLLADAFW::Geometry::GeometryType type);
template<class T>
const std::string bc_get_dae_name(T *node)
{
    return node->getName().size() ? node->getName() : node->getOriginalId();
}


CCL_NAMESPACE_END

#endif  __COLLADA_UTILS_H__