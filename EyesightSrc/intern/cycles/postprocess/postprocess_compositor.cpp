/*
 * Copyright 2011, Blender Foundation.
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
 *		Jeroen Bakker 
 *		Monique Dewanchand
 */


//extern "C" {
//#include "BKE_node.h"
//#include "BLI_threads.h"
//}

//#include "BLT_translation.h"

//#include "BKE_scene.h"

#include "postprocess/postprocess_compositor.h"
#include "postprocess/postprocess_postprocess.h"
#include "postprocess/postprocess_workscheduler.h"
#include "clew.h"
#include "postprocess/postprocess_moviedistortionoperation.h"

#include "render/scene.h"
#include "util/util_system.h"

CCL_NAMESPACE_BEGIN

//static ThreadMutex s_compositorMutex;
static bool is_compositorMutex_init = false;

//{{ robobeg : 2017-10-25
//void COM_execute(RenderData *rd, Scene *scene, bNodeTree *editingtree, int rendering,
void COM_execute(Scene *scene, pugi::pugi::xml_node editingtree, int rendering,
//}} robobeg : 2017-10-25
                 const ColorManagedViewSettings *viewSettings,
                 const ColorManagedDisplaySettings *displaySettings,
                 const char *viewName)
{
	/* initialize mutex, TODO this mutex init is actually not thread safe and
	 * should be done somewhere as part of blender startup, all the other
	 * initializations can be done lazily */
	if (is_compositorMutex_init == false)
    {
	//	BLI_mutex_init(&s_compositorMutex);
	    is_compositorMutex_init = true;
	}

	//BLI_mutex_lock(&s_compositorMutex);

	//if (editingtree->test_break(editingtree->tbh)) {
	//	// during editing multiple calls to this method can be triggered.
	//	// make sure one the last one will be doing the work.
	//	BLI_mutex_unlock(&s_compositorMutex);
	//	return;
	//}

	/* Make sure node tree has previews.
	 * Don't create previews in advance, this is done when adding preview operations.
	 * Reserved preview size is determined by render output for now.
	 */
	//float aspect = rd->xsch > 0 ? (float)rd->ysch / (float)rd->xsch : 1.0f;
	//BKE_node_preview_init_tree(editingtree, COM_PREVIEW_SIZE, (int)(COM_PREVIEW_SIZE * aspect), false);

	/* initialize workscheduler, will check if already done. TODO deinitialize somewhere */
	//bool use_opencl = (editingtree->flag & NTREE_COM_OPENCL) != 0;
    bool use_opencl = true;
	//WorkScheduler::initialize(use_opencl, BKE_render_num_threads(rd));
    WorkScheduler::initialize(use_opencl, system_cpu_thread_count());

	/* set progress bar to 0% and status to init compositing */
	//editingtree->progress(editingtree->prh, 0.0);
	//editingtree->stats_draw(editingtree->sdh, IFACE_("Compositing"));

	//bool twopass = (editingtree->flag & NTREE_TWO_PASS) > 0 && !rendering;
    bool twopass = false;
	/* initialize execution system */
	//if (twopass) {
	//	Postprocess *system = new Postprocess(rd, scene, editingtree, rendering, twopass, viewSettings, displaySettings, viewName);
	//	system->execute();
	//	delete system;
	//	
	//	if (editingtree->test_break(editingtree->tbh)) {
	//		// during editing multiple calls to this method can be triggered.
	//		// make sure one the last one will be doing the work.
	//		BLI_mutex_unlock(&s_compositorMutex);
	//		return;
	//	}
	//}

	//Postprocess *system = new Postprocess(rd, scene, editingtree, rendering, false,
	//                                              viewSettings, displaySettings, viewName);
    Postprocess *system = new Postprocess(scene, editingtree, rendering, false, viewSettings, displaySettings, viewName);
	system->execute();
	delete system;

	//BLI_mutex_unlock(&s_compositorMutex);
}

void COM_deinitialize()
{
	if (is_compositorMutex_init) 
    {
		//BLI_mutex_lock(&s_compositorMutex);
		WorkScheduler::deinitialize();
		is_compositorMutex_init = false;
		//BLI_mutex_unlock(&s_compositorMutex);
		//BLI_mutex_end(&s_compositorMutex);
	}
}


CCL_NAMESPACE_END