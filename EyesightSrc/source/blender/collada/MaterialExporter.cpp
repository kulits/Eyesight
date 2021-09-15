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

/** \file blender/collada/MaterialExporter.cpp
 *  \ingroup collada
 */


//{{ robobeg: 2018-06-15
#include <set>
//}} robobeg: 2018-06-15

#include "MaterialExporter.h"
//{{ robobeg: 2018-06-15
#include "AnimationExporter.h"
//}} robobeg: 2018-06-15
#include "COLLADABUUtils.h"
#include "collada_internal.h"
//{{ robobeg: 2018-06-14
#include "RNA_types.h"
#include "RNA_access.h"
#include "RNA_blender_cpp.h"
//}} robobeg: 2018-06-14
//{{ robobeg : 2017-11-29
#include "app/eyesight_version.h"
//}} robobeg : 2017-11-29

//{{ robobeg: 2018-06-18
extern "C"
{
#include "BKE_main.h"
}
//}} robobeg: 2018-06-18


/*static*/ struct Material* _find_material(Main* bmain, const std::string& strName )
{
    if (strName.empty() == true )
        return nullptr;

    for (struct Material *ma = (struct Material*) bmain->mat.first; ma; ma = (struct Material*) ma->id.next)
    {
        if (id_name(&ma->id) == strName)
            return ma;
    }

    return nullptr;
}

//{{ robobeg: 2018-06-18
//MaterialsExporter::MaterialsExporter(COLLADASW::StreamWriter *sw, const ExportSettings *export_settings) : COLLADASW::LibraryMaterials(sw), export_settings(export_settings)
//{
//	/* pass */
//}

MaterialsExporter::MaterialsExporter(COLLADASW::StreamWriter *sw, bContext *C, const ExportSettings *export_settings) 
    : COLLADASW::LibraryMaterials(sw), 
    mContext(C),
    scene(CTX_data_scene(C)),
    export_settings(export_settings)
{
    /* pass */
}
//}} robobeg: 2018-06-18

//{{ robobeg: 2018-06-18
//void MaterialsExporter::exportMaterials(Scene *sce)
void MaterialsExporter::exportMaterials()
//}} robobeg: 2018-06-18
{
//{{ robobeg: 2018-06-18
    Scene* sce = scene;
//}} robobeg: 2018-06-18

	if (this->export_settings->export_texture_type == BC_TEXTURE_TYPE_MAT)
	{
		if (hasMaterials(sce)) {
			openLibrary();

			MaterialFunctor mf;
//{{ robobeg: 2018-06-18
			//mf.forEachMaterialInExportSet<MaterialsExporter>(sce, *this, this->export_settings->export_set);
            mf.forEachMaterialInExportSet<MaterialsExporter>(*this, this->export_settings->export_set);
//}} robobeg: 2018-06-18

			closeLibrary();
		}
	}

	else {
		std::set<Image *> uv_images = bc_getUVImages(sce, !this->export_settings->active_uv_only);
		if (uv_images.size() > 0) {
			openLibrary();
			std::set<Image *>::iterator uv_images_iter;
			for (uv_images_iter = uv_images.begin();
				uv_images_iter != uv_images.end();
				uv_images_iter++) {

				Image *ima = *uv_images_iter;
				std::string matid(id_name(ima));

				openMaterial(get_material_id_from_id(matid), translate_id(matid));
//{{ robobeg : 2017-11-14
				//std::string efid = translate_id(matid) + "-effect";
                std::string efid = translate_id(matid) + "-fx";
//}} robobeg : 2017-11-14
				addInstanceEffect(COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, efid));
				closeMaterial();
			}
			closeLibrary();
		}
	}

}

bool MaterialsExporter::hasMaterials(Scene *sce)
{
	LinkNode *node;
	for (node=this->export_settings->export_set; node; node = node->next) {
		Object *ob = (Object *)node->link;
		int a;
		for (a = 0; a < ob->totcol; a++) {
			Material *ma = give_current_material(ob, a + 1);

			// no material, but check all of the slots
			if (!ma) continue;

			return true;
		}
	}
	return false;
}

void MaterialsExporter::operator()(Material *ma, Object *ob)
{
	std::string name(id_name(ma));

//{{ robobeg: 2018-06-15

	//openMaterial(get_material_id(ma), translate_id(name));

//{{ robobeg : 2017-11-14
	//std::string efid = translate_id(name) + "-effect";
    std::string efid = translate_id(name) + "-fx";
//}} robobeg : 2017-11-14
	//addInstanceEffect(COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, efid));

	//closeMaterial();

    COLLADASW::Material cmat(mSW, COLLADASW::URI(COLLADABU::Utils::EMPTY_STRING, efid), get_material_id(ma), translate_id(name));

    exportBlenderProfile(cmat, ma);

    addMaterial(cmat);

//}} robobeg: 2018-06-15
}


//{{ robobeg : 2018-06-15

//static bool _compareNodetree(bNodeTree* btree, bNodeTree* btreeOrg)
//{
//    if (btree == nullptr || btreeOrg == nullptr)
//        return false;
//
//}


static void exportBlenderProfile_recursively(COLLADASW::Material &mla, bNodeTree* btree, std::set<std::pair<std::string, std::string> >& setNodeParam)
{
    if (btree == nullptr)
        return;

    if (btree->adt && btree->adt->action)
    {
        std::pair<std::string, std::string> strNodeParam;

        for (FCurve *fcu = (FCurve*)btree->adt->action->curves.first; fcu; fcu = fcu->next)
        {
            SocketValue svalue;
            if ( BL::ShaderNode b_node  = AnimationExporter::extract_nodes_socket(btree, fcu->rna_path, strNodeParam.second, svalue) )
            {
                strNodeParam.first = b_node.name();
                if (setNodeParam.find(strNodeParam) != setNodeParam.end())
                    continue;
                setNodeParam.emplace(strNodeParam);
                std::string strNodeSocket = strNodeParam.first + ":" + strNodeParam.second;
                switch (svalue.type)
                {
                case SOCK_BOOLEAN:
                    mla.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, strNodeSocket.c_str(), (bool)svalue.iValue);
                    break;
                case SOCK_INT:
                    mla.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, strNodeSocket.c_str(), svalue.iValue, strNodeSocket);
                    break;
                case SOCK_FLOAT:
                    mla.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, strNodeSocket.c_str(), svalue.afValue[0], strNodeSocket);
                    break;
                case SOCK_VECTOR:
                    mla.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, strNodeSocket.c_str(), svalue.afValue[0], svalue.afValue[1], svalue.afValue[2], strNodeSocket);
                    break;
                case SOCK_RGBA:
                    mla.addExtraTechniqueParameter(EYESIGHT_DAE_PROFILE, strNodeSocket.c_str(), svalue.afValue[0], svalue.afValue[1], svalue.afValue[2], svalue.afValue[3], strNodeSocket);
                    break;
                }
            }
        }
    }

    for (bNode *node = (bNode*)btree->nodes.first; node; node = node->next)
    {
        if (node->type == NODE_GROUP)
        {
            exportBlenderProfile_recursively(mla, (bNodeTree *)node->id, setNodeParam);
        }
    }
}


bool MaterialsExporter::exportBlenderProfile(COLLADASW::Material &mla, Material* mat)
{
    if (!this->export_settings->use_eyesight_profile)
        return false;

    if (!(mat && mat->use_nodes && mat->nodetree))
        return false;

    std::set<std::pair<std::string, std::string> > setNodeParam;

    //std::string strMatName = id_name(mat);
    //size_t szMatName = strMatName.size();
    //if (szMatName >= 4 && strMatName[szMatName - 4] == '.'
    //    && strMatName[szMatName - 3] >= '0' && strMatName[szMatName - 3] >= '9'
    //    && strMatName[szMatName - 2] >= '0' && strMatName[szMatName - 2] >= '9'
    //    && strMatName[szMatName - 1] >= '0' && strMatName[szMatName - 1] >= '9')
    //{
    //    std::string strMarOrg;
    //    strMarOrg.assign(strMatName.begin(), strMatName.begin() + (szMatName - 4));
    //    Material* matOrg = _find_material(CTX_data_main(mContext), strMarOrg);
    //    if (matOrg != nullptr && matOrg->use_nodes && matOrg->nodetree )
    //    {
    //        bool bResult = _compareNodetree(mat->nodetree, matOrg->nodetree);
    //    }
    //}

    exportBlenderProfile_recursively(mla, mat->nodetree, setNodeParam);

    return true;
}
//}} robobeg : 2018-06-15
