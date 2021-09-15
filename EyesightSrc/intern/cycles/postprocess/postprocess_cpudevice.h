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

#ifndef _POSTPROCESS_PostprocessCPUDevice_h
#define _POSTPROCESS_PostprocessCPUDevice_h

#include "postprocess/postprocess_device.h"

CCL_NAMESPACE_BEGIN


/**
 * @brief class representing a CPU device.
 * @note for every hardware thread in the system a PostprocessCPUDevice instance will exist in the workscheduler
 */
class PostprocessCPUDevice : public PostprocessDevice {
public:
	PostprocessCPUDevice(int thread_id);

	/**
	 * @brief execute a WorkPackage
	 * @param work the WorkPackage to execute
	 */
	void execute(WorkPackage *work);

	int thread_id() { return m_thread_id; }

protected:
	int m_thread_id;
};

CCL_NAMESPACE_END
#endif
