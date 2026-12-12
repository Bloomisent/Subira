#include <iostream>

#include "../include/diagnostic.hpp"

void DiagnosticEngine::report(
    DiagnosticLevel level,
    SourceLocation location,
    const std::string& message
) {
    diagnostics.push_back({
        level,
        location,
        message
    });
}

void DiagnosticEngine::error(
    SourceLocation location,
    const std::string& message
) {
    report(DiagnosticLevel::Error, location, message);
}

void DiagnosticEngine::warning(
    SourceLocation location,
    const std::string& message
) {
    report(DiagnosticLevel::Warning, location, message);
}

void DiagnosticEngine::print_all() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        const char* level = "note";

        switch (diagnostic.level) {
            case DiagnosticLevel::Error:
                level = "error";
                break;

            case DiagnosticLevel::Warning:
                level = "warning";
                break;

            case DiagnosticLevel::Note:
                level = "note";
                break;
        }

        std::cerr
            << level << ": "
            << "file " << diagnostic.location.file_id
            << ":"
            << diagnostic.location.line
            << ":"
            << diagnostic.location.column
            << ": "
            << diagnostic.message
            << '\n';
    }
}

bool DiagnosticEngine::has_errors() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.level == DiagnosticLevel::Error) {
            return true;
        }
    }

    return false;
}
