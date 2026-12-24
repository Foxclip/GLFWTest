// stb_image_write.h uses sprintf; must be set before any include, since
// stdio.h bakes the C4996 deprecation in at its own include (as in GLVX).
#define _CRT_SECURE_NO_WARNINGS
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
