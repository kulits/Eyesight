#include "collada/collada_utils.h"

CCL_NAMESPACE_BEGIN

std::string bc_url_encode(std::string data)
{
    /* XXX We probably do not need to do a full encoding.
    * But in case that is necessary,then it can be added here.
    */
    return bc_replace_string(data, "#", "%23");
}

std::string bc_replace_string(std::string data, const std::string& pattern,
    const std::string& replacement)
{
    size_t pos = 0;
    while ((pos = data.find(pattern, pos)) != std::string::npos) {
        data.replace(pos, pattern.length(), replacement);
        pos += replacement.length();
    }
    return data;
}

const char *bc_primTypeToStr(COLLADAFW::MeshPrimitive::PrimitiveType type)
{
    switch (type) {
    case COLLADAFW::MeshPrimitive::LINES:
        return "LINES";
    case COLLADAFW::MeshPrimitive::LINE_STRIPS:
        return "LINESTRIPS";
    case COLLADAFW::MeshPrimitive::POLYGONS:
        return "POLYGONS";
    case COLLADAFW::MeshPrimitive::POLYLIST:
        return "POLYLIST";
    case COLLADAFW::MeshPrimitive::TRIANGLES:
        return "TRIANGLES";
    case COLLADAFW::MeshPrimitive::TRIANGLE_FANS:
        return "TRIANGLE_FANS";
    case COLLADAFW::MeshPrimitive::TRIANGLE_STRIPS:
        return "TRIANGLE_STRIPS";
    case COLLADAFW::MeshPrimitive::POINTS:
        return "POINTS";
    case COLLADAFW::MeshPrimitive::UNDEFINED_PRIMITIVE_TYPE:
        return "UNDEFINED_PRIMITIVE_TYPE";
    }
    return "UNKNOWN";
}

const char *bc_geomTypeToStr(COLLADAFW::Geometry::GeometryType type)
{
    switch (type) {
    case COLLADAFW::Geometry::GEO_TYPE_MESH:
        return "MESH";
    case COLLADAFW::Geometry::GEO_TYPE_SPLINE:
        return "SPLINE";
    case COLLADAFW::Geometry::GEO_TYPE_CONVEX_MESH:
        return "CONVEX_MESH";
    case COLLADAFW::Geometry::GEO_TYPE_UNKNOWN:
    default:
        return "UNKNOWN";
    }
}

CCL_NAMESPACE_END