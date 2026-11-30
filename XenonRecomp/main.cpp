#include "pch.h"
#include "test_recompiler.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fstream>

// Export one analyzed PPC function as an offline reference. It is NOT
// native x86 game code; do not link it into the original PC executable.
static int exportHulkFunction(int argc, char** argv)
{
    if (argc != 5) {
        std::fprintf(stderr, "Usage: XenonRecomp --hulk-function config.toml address output.cpp\n");
        return 2;
    }
    char* end = nullptr;
    errno = 0;
    const auto address = std::strtoull(argv[3], &end, 0);
    if (errno || end == argv[3] || *end || address > 0xffffffffull || (address & 3) ||
        !std::filesystem::is_regular_file(argv[2]) || std::filesystem::exists(argv[4]))
        return 2;
    Recompiler recompiler;
    if (!recompiler.LoadConfig(argv[2])) return 1;
    recompiler.Analyse();
    const Function* match = nullptr;
    for (const auto& fn : recompiler.functions) {
        if (fn.base != address) continue;
        if (match && match->size != fn.size) return 1;
        match = &fn;
    }
    if (!match || !match->size || (match->size & 3) || match->size > (1u << 20)) return 1;
    bool inCode = false;
    for (const auto& section : recompiler.image.sections) {
        if (!(section.flags & SectionFlags_Code) || !section.data || match->base < section.base)
            continue;
        const auto offset = match->base - section.base;
        if (offset <= section.size && match->size <= section.size - offset) {
            inCode = true;
            break;
        }
    }
    if (!inCode || !recompiler.Recompile(*match) || recompiler.out.empty()) return 1;
    std::ofstream out(argv[4], std::ios::binary);
    out << "// Offline PPC reference only. Not a native x86 ABI implementation.\n";
    out.write(recompiler.out.data(), static_cast<std::streamsize>(recompiler.out.size()));
    out.close();
    return out ? 0 : 1;
}


int main(int argc, char* argv[])
{
    if (argc > 1 && std::strcmp(argv[1], "--hulk-function") == 0)
        return exportHulkFunction(argc, argv);
#ifndef XENON_RECOMP_CONFIG_FILE_PATH
    if (argc < 3)
    {
        printf("Usage: XenonRecomp [input TOML file path] [PPC context header file path]");
        return EXIT_SUCCESS;
    }
#endif

    const char* path = 
    #ifdef XENON_RECOMP_CONFIG_FILE_PATH
        XENON_RECOMP_CONFIG_FILE_PATH
    #else
        argv[1]
    #endif
        ;

    if (std::filesystem::is_regular_file(path))
    {
        Recompiler recompiler;
        if (!recompiler.LoadConfig(path))
            return -1;

        recompiler.Analyse();

        auto entry = recompiler.image.symbols.find(recompiler.image.entry_point);
        if (entry != recompiler.image.symbols.end())
        {
            entry->name = "_xstart";
        }

        const char* headerFilePath =
#ifdef XENON_RECOMP_HEADER_FILE_PATH
            XENON_RECOMP_HEADER_FILE_PATH
#else
            argv[2]
#endif
            ;

        recompiler.Recompile(headerFilePath);
    }
    else
    {
        TestRecompiler::RecompileTests(path, argv[2]);
    }

    return EXIT_SUCCESS;
}
