// Memory for the Helix decoders (ARVIS version: plain zeroed heap blocks).
#include <stdlib.h>
#include "helix_memory.h"
void* helix_malloc(int size) { return calloc(1, size); }
void helix_free(void* ptr) { free(ptr); }
