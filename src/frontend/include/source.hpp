#pragma once

#include <cstddef>
#include <cstdint>

struct SourceLocation {
    uint32_t file_id = 0;

    size_t offset = 0;

    uint32_t line = 1;
    uint32_t column = 1;
};
