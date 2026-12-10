#include "../../utils/product_diagnostics.h"
#include <cstdlib>

static void check(bool value) { if (!value) std::abort(); }
int main() {
    check(!cmclDiagnosticLogAllowed(0, 0, "Downloader", "debug"));
    check(cmclDiagnosticLogAllowed(1, 0, "Downloader", "debug"));
    check(cmclDiagnosticLogAllowed(0, 1, "JVM", "starting backend"));
    check(!cmclDiagnosticLogAllowed(0, 1, "INPUT_TRACE", "sample"));
    check(!cmclDiagnosticLogAllowed(1, 1, "INPUT_TRACE", "sample"));
    check(cmclDiagnosticLogAllowed(5, 1, "INPUT_TRACE", "sample"));
    check(!cmclDiagnosticLogAllowed(0, 1, "GLFW", "CMCL_LOOK delta"));
    for (int severity = 2; severity <= 4; ++severity) {
        check(cmclDiagnosticLogAllowed(0, severity, "INPUT_TRACE", "CMCL_LOOK failure"));
        check(cmclDiagnosticLogAllowed(0, severity, nullptr, nullptr));
    }
}
