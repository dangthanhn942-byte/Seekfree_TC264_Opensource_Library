#ifndef _Inverse_Perspective_Mapping_h
#define _Inverse_Perspective_Mapping_h

#include "zf_common_headfile.h"

void IPM_init(float ay, float ax);

void IPM(sint16 x, sint16 y, float *result);

bool Re_IPM(float x, float y, int *result);

#endif
