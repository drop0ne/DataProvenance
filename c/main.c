#include "provenance.h"
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
int main(int argc, char **argv)
{
    if (argc < 3 || argc > 4) {
        fputs("Usage: stamp DATASET STEP [PARENT]\n", stderr);
        return 2;
    }
#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) < 0 || _setmode(_fileno(stdout), _O_BINARY) < 0)
        return 1;
#endif
    char out[DP_CAP];
    dp_status status = dp_stamp(stdin, argv[1], argv[2], argc == 4 ? argv[3] : "-", out);
    if (status != DP_OK) {
        fprintf(stderr, "DP1 failure %d\n", (int)status);
        return status == DP_INVALID || status == DP_LIMIT ? 2 : 1;
    }
    if (fputs(out, stdout) == EOF || fflush(stdout)) { perror("stdout"); return 1; }
    return 0;
}
