#include "provenance.hpp"
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
int main(int argc, char **argv) {
    if (argc < 3 || argc > 4) {
        std::fputs("Usage: stamp DATASET STEP [PARENT]\n", stderr);
        return 2;
    }
#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) < 0 || _setmode(_fileno(stdout), _O_BINARY) < 0)
        return 1;
#endif
    try {
        auto row = provenance::stamp(stdin, argv[1], argv[2], argc == 4 ? argv[3] : "-");
        if (std::fputs(row.c_str(), stdout) == EOF || std::fflush(stdout))
            throw std::runtime_error("output failure");
    } catch (const std::logic_error &e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 2;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
