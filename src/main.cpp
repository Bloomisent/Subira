#include <cstdlib>
#include <cstdio>
#include <cstddef>
#include <cstring>

#include "frontend/include/lexer.hpp"
#include "frontend/include/parser.hpp"

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

int current_line = 1;
int current_col = 1;

Scope_T* g_subira_gc_root_scope = NULL;
char* g_subira_library_dir;

char version[] = "v3.1.0";

char* exe_directory(const char* argv0) {
    char buf[4096];
#ifdef _WIN32
    DWORD n = GetModuleFileNameA(NULL, buf, sizeof buf);
    if (n > 0 && n < sizeof buf) return get_directory(buf);
#elif defined(__APPLE__)
    uint32_t sz = sizeof buf;
    if (_NSGetExecutablePath(buf, &sz) == 0) return get_directory(buf);
#else
    ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n > 0) { buf[n] = '\0'; return get_directory(buf); }
#endif
    return get_directory(argv0);   /* last-resort fallback */
}

char* read_file_to_string(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror("Error opening file");
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        perror("Error seeking file");
        fclose(file);
        return NULL;
    }

    long file_size = ftell(file);
    if (file_size < 0) {
        perror("Error getting file size");
        fclose(file);
        return NULL;
    }
    rewind(file);
    char *buffer = (char*)malloc(file_size + 1);
    if (buffer == NULL) {
        perror("Memory allocation failed");
        fclose(file);
        return NULL;
    }
    size_t bytes_read = fread(buffer, 1, file_size, file);
    buffer[bytes_read] = '\0';
    fclose(file);
    return buffer;
}

bool ends_with(const char *str, const char *suffix) {
    if (!str || !suffix) return false;

    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) return false;
    return strcmp(str + (str_len - suffix_len), suffix) == 0;
}

int main(int argc, char** argv){
    g_subira_library_dir = join_path(exe_directory(argv[0]), "src/libs/");

    if (argc < 2){
        printf("Inadequate amount of arguments\n");
        exit(1);
        return 1;
    }
    if (argv[1] != NULL) {
        if (strcmp(argv[1], "--version") == 0){
            printf("Subira Version: %s", version);
            exit(1);
            return 1;
        };
        if (!ends_with(argv[1], ".sb")) {
            printf("Invalid file type, try a '.sb' file extension.\n");
            exit(1);
            return 1;
        }

        char* contents = read_file_to_string(argv[1]);

        if (contents != NULL) {
            Lexer_T* Lexer = Init_Lexer(contents);
            Parser_T* Parser = Init_Parser(Lexer);
            Parser->current_dir = get_directory(argv[1]);
            g_subira_gc_root_scope = Parser->Scope;

            AST_T* root = Parser_Parse(Parser, Parser->Scope);
            free(Lexer);
            free(Parser);
            free(contents);
        } else {
            printf("FILE IS NULL.\n");
        }
        return 0;
    } else {
        printf("Invalid arguments, argument 1 is NULL or not a valid path.\n");
        exit(100);
    }
    return 0;
}
