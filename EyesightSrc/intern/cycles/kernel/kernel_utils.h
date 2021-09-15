#ifndef __KERNEL_UTILS_H__
#define __KERNEL_UTILS_H__

#ifdef __DENOISING_ENHANCE_DOF__

CCL_NAMESPACE_BEGIN

ccl_device_inline bool kernel_utils_is_use_denoising_dof(const KernelCamera* pKernelCamera)
{
	return pKernelCamera->aperturesize > 0.0f
		|| pKernelCamera->num_motion_steps != 0
		|| pKernelCamera->type == CAMERA_PERSPECTIVE && pKernelCamera->have_perspective_motion;
}

CCL_NAMESPACE_END

#endif  __DENOISING_ENHANCE_DOF__



#endif // #ifndef __KERNEL_UTILS_H__