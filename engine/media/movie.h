#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct Movie Movie;
Movie *movieOpen(const char *path);
const uint32_t *movieNext(Movie *, double *duration);
void movieClose(Movie *);
#ifdef __cplusplus
}
#endif
