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
 * Contributor(s): Chingiz Dyussenov, Arystanbek Dyussenov, Jan Diederich, Tod Liverseed,
 *                 Nathan Letwory
 *
 * ***** END GPL LICENSE BLOCK *****
 */

/** \file MaterialExporter.h
 *  \ingroup collada
 */

#ifndef __MATERIALEXPORTER_H__
#define __MATERIALEXPORTER_H__

#include <string>
#include <vector>
//{{ robobeg: 2018-06-15
#include <set>
//}} robobeg: 2018-06-15

#include "COLLADASWLibraryMaterials.h"
//{{ robobeg : 2018-06-15
#include "COLLADASWMaterial.h"
//}} robobeg : 2018-06-15
#include "COLLADASWStreamWriter.h"

extern "C" {
    #include "BKE_fcurve.h"
	#include "BKE_material.h"
    
	#include "DNA_material_types.h"
	#include "DNA_object_types.h"
	#include "DNA_scene_types.h"
//{{ robobeg: 2018-06-12
    #include "DNA_node_types.h"
    #include "DNA_anim_types.h"
    #include "DNA_action_types.h"
    #include "DNA_curve_types.h"

struct bContext;
struct Scene;
//}} robobeg: 2018-06-12
}

#include "GeometryExporter.h"
#include "collada_internal.h"
#include "ExportSettings.h"

class MaterialsExporter: COLLADASW::LibraryMaterials
{
public:

//{{ robobeg: 2018-06-18
	//MaterialsExporter(COLLADASW::StreamWriter *sw, const ExportSettings *export_settings);
	//void exportMaterials(Scene *sce);
    MaterialsExporter(COLLADASW::StreamWriter *sw, bContext *C, const ExportSettings *export_settings);
    void exportMaterials();
//}} robobeg: 2018-06-18
	void operator()(Material *ma, Object *ob);

private:
	bool hasMaterials(Scene *sce);

//{{ robobeg : 2018-06-15
    bool exportBlenderProfile(COLLADASW::Material &mla, Material* mat);
//}} robobeg : 2018-06-15

	const ExportSettings *export_settings;
//{{ robobeg: 2018-06-18
    bContext  *mContext;
    Scene     *scene;
//}} robobeg: 2018-06-18
};

// used in forEachMaterialInScene
template <class Functor>
class ForEachMaterialFunctor
{
//{{ robobeg: 2018-06-15
	//std::vector<std::string> mMat; // contains list of material names, to avoid duplicate calling of f
    std::set<std::string> setMat;
//}} robobeg: 2018-06-15
	Functor *f;
public:
	ForEachMaterialFunctor(Functor*f) : f(f) {}
	
	void operator ()(Object *ob)
	{
		int a;
		for (a = 0; a < ob->totcol; a++) {

			Material *ma = give_current_material(ob, a+1);

			if (!ma) continue;

			std::string translated_id = translate_id(id_name(ma));
//{{ robobeg: 2018-06-15
			//if (find(mMat.begin(), mMat.end(), translated_id) == mMat.end()) 
            if (setMat.find(translated_id) == setMat.end())
//}} robobeg: 2018-06-15
            {
				(*this->f)(ma, ob);

//{{ robobeg: 2018-06-15
				//mMat.push_back(translated_id);
                setMat.emplace(translated_id);
//}} robobeg: 2018-06-15
			}
		}
	}
};

struct MaterialFunctor {
	// calls f for each unique material linked to each object in sce
	// f should have
	// void operator()(Material *ma)
	template<class Functor>
//{{ robobeg: 2018-06-18
	//void forEachMaterialInExportSet(Scene *sce, Functor &f, LinkNode *export_set)
    void forEachMaterialInExportSet(Functor &f, LinkNode *export_set)   
//}} robobeg: 2018-06-18
	{
		ForEachMaterialFunctor<Functor> matfunc(&f);
		GeometryFunctor gf;
//{{ robobeg: 2018-06-18
		//gf.forEachMeshObjectInExportSet<ForEachMaterialFunctor<Functor> >(sce, matfunc, export_set);
        gf.forEachMeshObjectInExportSet<ForEachMaterialFunctor<Functor> >(matfunc, export_set);
//}} robobeg: 2018-06-18
	}
};


#endif

