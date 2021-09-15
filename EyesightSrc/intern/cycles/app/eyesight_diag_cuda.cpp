#include <stdio.h>
#include <stdlib.h>

#ifdef WITH_CUDA_DYNLOAD
#include "cuew.h"
#endif /*WITH_CUDA_DYNLOAD*/


int main(int argc, const char **argv)
{
#ifdef WITH_CUDA_DYNLOAD
    int cuew_result = cuewInit(CUEW_INIT_CUDA);
    if (cuew_result == CUEW_SUCCESS) {
        printf("CUDA driver is detected.\n");
        /* Detect driver version. */
        int driver_version = 1000;
        if (cuDriverGetVersion)
            cuDriverGetVersion(&driver_version);
        if (driver_version < 8000)
        {
            printf("CUDA driver version 8.0 or higher is required. Update to the latest nVIDIA driver.\n");
            return 2;
        }
        printf("CUDA driver version 8.0 or higher is detected.\n");
        return EXIT_SUCCESS;
    }
    printf("CUDA driver is not detected.\n");
    return EXIT_FAILURE;
#else
    return EXIT_SUCCESS;	
#endif /*WITH_CUDA_DYNLOAD*/

}