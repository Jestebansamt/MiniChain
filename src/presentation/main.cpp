#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#include "infrastructure/JsonlEventSink.hpp"
#include "presentation/ConsoleEventSink.hpp"
#include "presentation/Demo.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {

void printUsage() {
    std::cout << "Uso: minichain [--bits N] [--out events.jsonl]\n"
                 "  --bits N   dificultad: bits iniciales del hash que deben ser 0 (por defecto 22)\n"
                 "  --out F    archivo de eventos (por defecto events.jsonl)\n";
}

// El visor se abre con doble clic (file://), donde el navegador no deja leer archivos con fetch.
// Por eso, además del JSONL, se escribe viewer/events.js, que la página carga con <script>.
void writeViewerBundle(const fs::path& jsonl) {
    fs::path viewerDir;
    for (const fs::path candidate : {"viewer", "../viewer", "../../viewer"}) {
        if (fs::exists(candidate / "index.html")) {
            viewerDir = candidate;
            break;
        }
    }
    if (viewerDir.empty()) {
        std::cout << "  (no encontré la carpeta viewer/: abre el visor y carga " << jsonl.string() << " a mano)\n";
        return;
    }

    std::ifstream in(jsonl, std::ios::binary);
    std::ofstream out(viewerDir / "events.js", std::ios::binary | std::ios::trunc);
    out << "// Generado por minichain a partir de " << jsonl.filename().string() << ". No editar.\n";
    out << "window.MINICHAIN_EVENTS = [\n";
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        out << (first ? "" : ",\n") << line;
        first = false;
    }
    out << "\n];\n";
    std::cout << "  Visor listo: abre " << fs::absolute(viewerDir / "index.html").lexically_normal().string() << '\n';
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    minichain::DemoOptions options;
    std::string outPath = "events.jsonl";

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--bits" && i + 1 < argc) {
            options.difficultyBits = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 10));
        } else if (arg == "--out" && i + 1 < argc) {
            outPath = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else {
            std::cerr << "Argumento desconocido: " << arg << "\n";
            printUsage();
            return 2;
        }
    }
    if (options.difficultyBits == 0 || options.difficultyBits > 32) {
        std::cerr << "--bits debe estar entre 1 y 32\n";
        return 2;
    }

    std::cout << "\n  MiniChain · simulación de red con 3 nodos · dificultad " << options.difficultyBits
              << " bits\n\n";

    try {
        {
            minichain::JsonlEventSink jsonl(outPath);
            minichain::ConsoleEventSink console;
            minichain::TeeEventSink sink({&jsonl, &console});
            minichain::runDemo(options, sink);
        }
        std::cout << "\n  Eventos escritos en " << fs::absolute(outPath).lexically_normal().string() << '\n';
        writeViewerBundle(outPath);
    } catch (const std::exception& e) {
        std::cerr << "\nError: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
