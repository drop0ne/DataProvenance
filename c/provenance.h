#ifndef PROVENANCE_H
#define PROVENANCE_H
#include <stdio.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { DP_CAP = 320 };
typedef enum { DP_OK, DP_INVALID, DP_LIMIT, DP_IO, DP_DIGEST } dp_status;
/* Read from the current offset to EOF. The caller owns the stream.
   out must hold DP_CAP bytes. On failure it contains an empty string. */
dp_status dp_stamp(FILE *source, const char *dataset, const char *step,
                   const char *parent, char out[DP_CAP]);
#ifdef __cplusplus
}
#endif
#endif
