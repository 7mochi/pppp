#include <pppp/capi.h>
#include <string.h>

static int valid_backend(const char* backend) {
    return strcmp(backend, "scalar") == 0 || strcmp(backend, "sse2") == 0 || strcmp(backend, "ssse3") == 0 ||
           strcmp(backend, "avx") == 0 || strcmp(backend, "avx2") == 0 || strcmp(backend, "avx512") == 0 ||
           strcmp(backend, "neon") == 0;
}

int main(void) {
    const char* parser;
    const char* math;

    if (Pppp_Version() == 0) return 1;
    if (Pppp_VersionNumber() != PPPP_VERSION_NUMBER) return 2;

    parser = Pppp_ParserBackend();
    if (parser == 0) return 3;
    if (!valid_backend(parser)) return 4;

    math = Pppp_MathBackend();
    if (math == 0) return 5;
    if (!valid_backend(math)) return 6;

    return 0;
}
