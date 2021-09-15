

#ifndef __COLLADA_IMPORTSETTINGS_H__
#define __COLLADA_IMPORTSETTINGS_H__

//#include "collada.h"
#include <string>
#include "util/util_types.h"

CCL_NAMESPACE_BEGIN

struct ColladaImportSettings {
public:
	//bool import_units;
	bool find_chains;
	bool auto_connect;
	bool fix_orientation;
	int  min_chain_length;
    std::string pathbase;
    std::string exebase;
	std::string filename;
	bool keep_bind_info;
    bool dae_clockwise;
    float3  dae_translation;
    float3 dae_rotation;
    float  dae_scale;
    float  material_scale;
    float  ao_scale;
    bool   overlap_tolerant;

    ColladaImportSettings()
    {
        //import_units = false;
        find_chains = false;
        auto_connect = false;
        fix_orientation = false;
        min_chain_length = false;
        pathbase.clear();
        exebase.clear();
        filename.clear();
        keep_bind_info = false;
        dae_clockwise = false;
        dae_translation = make_float3(0, 0, 0);
        dae_rotation = make_float3(0, 0, 0);
        dae_scale = 1.f;
        material_scale = 1.f;
        ao_scale = 1.f;
        overlap_tolerant = false;
    }
};

CCL_NAMESPACE_END

#endif
