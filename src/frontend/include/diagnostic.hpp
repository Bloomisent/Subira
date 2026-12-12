#pragma once

#include <string>
#include <vector>

#include "source.hpp"

enum class DiagnosticLevel {
    Note,
    Warning,
    Error
};

struct Diagnostic {
    DiagnosticLevel level;
    SourceLocation location;

    std::string message;
};

class DiagnosticEngine {
public:
    void report(
        DiagnosticLevel level,
        SourceLocation location,
        const std::string& message
    );

    void error(
        SourceLocation location,
        const std::string& message
    );

    void warning(
        SourceLocation location,
        const std::string& message
    );

    void print_all() const;

    bool has_errors() const;

private:
    std::vector<Diagnostic> diagnostics;
};
