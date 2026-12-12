#pragma once

#include <cstddef>
#include <cstdint>

struct SourceLocation {
    uint32_t file_id = 0;

    size_t offset = 0;

    int line = 1;
    int column = 1;
};
