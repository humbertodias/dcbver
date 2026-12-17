#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#elif !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef _WIN32
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
#endif

#define DCB_MAGIC "dcb\x0d\x0a\x1f\x00\x00"
#define DCL_MAGIC "dcl\x0d\x0a\x1f\x00\x00"
#define DC3_MAGIC "dc3\x0d\x0a\x1f\x00\x00"
#define DL3_MAGIC "dl3\x0d\x0a\x1f\x00\x00"
#define DCB_STUB_MAGIC "DCB Stub\x1a\x0d\x0a"
#define DC3_STUB_MAGIC "DC3 Stub\x1a\x0d\x0a"

#define DIV1_STUB_SIZE 8819
#define DIV2_STUB_SIZE 602
#define DIV2_LOADER_OFFSET 543
#define DIV2_LOADER "DIV32RUN.DLL"
#define DIV2_GAME_HEADER_SIZE 40

enum div_engine { NO_DIV, DIV_1, DIV_2, DIV_DX };

static const char *const div_names[] = {
    [DIV_1] = "DIV 1",
    [DIV_2] = "DIV 2",
    [DIV_DX] = "DIV DX",
};

static const struct {
    unsigned char magic[8];
    const char *engine;
    unsigned int version;
    size_t version_size;
} engines[] = {
    { DCB_MAGIC, "Fenix",    0x0000, 4 },
    { DCB_MAGIC, "Fenix",    0x0100, 4 },
    { DCB_MAGIC, "Fenix",    0x0200, 4 },
    { DCB_MAGIC, "Fenix",    0x0300, 4 },
    { DCB_MAGIC, "Fenix",    0x0400, 4 },
    { DCB_MAGIC, "Fenix",    0x0500, 4 },
    { DCB_MAGIC, "Fenix",    0x0600, 4 },
    { DCB_MAGIC, "BennuGD",  0x0700, 4 },
    { DCB_MAGIC, "BennuGD",  0x0710, 4 },
    { DCL_MAGIC, "BennuGD",  0x0710, 4 },
    { DCB_MAGIC, "PixTudio", 0x0710, 4 },
    { DCL_MAGIC, "PixTudio", 0x0710, 4 },
    { DCB_MAGIC, "PixTudio", 0x0800, 4 },
    { DCL_MAGIC, "PixTudio", 0x0800, 4 },
    { DCB_MAGIC, "BennuGD2", 0x0800, 8 },
    { DCL_MAGIC, "BennuGD2", 0x0800, 8 },
    { DCB_MAGIC, "BennuGD2", 0x0801, 8 },
    { DCL_MAGIC, "BennuGD2", 0x0801, 8 },
    { DC3_MAGIC, "BennuGD3", 0x0801, 8 },
    { DL3_MAGIC, "BennuGD3", 0x0801, 8 },
};

static void print_headers(void)
{
    printf("%-23s  %-10s  %-11s  %s\n",
           "Signature (hex)", "Engine", "DCB version", "Version bytes");

    for (size_t i = 0; i < sizeof engines / sizeof engines[0]; ++i) {
        const unsigned char *magic = engines[i].magic;

        printf("%02x", (unsigned int)magic[0]);
        for (size_t j = 1; j < sizeof engines[i].magic; ++j)
            printf(" %02x", (unsigned int)magic[j]);

        printf("  %-10s  0x%04X       %zu\n",
               engines[i].engine, engines[i].version, engines[i].version_size);
    }

    printf("\n%-10s  %s\n", "Engine", "File marker");
    printf("%-10s  MZ stub with DIV at 0x1c\n", div_names[DIV_1]);
    printf("%-10s  MZ stub with %s at 0x%x\n",
           div_names[DIV_2], DIV2_LOADER, (unsigned int)DIV2_LOADER_OFFSET);
    printf("%-10s  DX trailer pointing to an embedded DIV 2 executable\n",
           div_names[DIV_DX]);
    printf("%-10s  Native runtime marker with matching .dat bytecode\n", div_names[DIV_DX]);
    printf("%-10s  DCB Stub trailer with a 4-byte offset to DCB bytecode\n", "BennuGD");
    printf("%-10s  DCB Stub trailer with an 8-byte offset to DCB bytecode\n", "BennuGD2");
    printf("%-10s  DC3 Stub trailer with an 8-byte offset to DC3 bytecode\n", "BennuGD3");
    printf("%-10s  PE with Gemix runtime markers and appended bytecode\n", "Gemix");
    printf("%-10s  GBC program and source names followed by GMX_mod_stdmain\n", "Gemix");
    printf("%-10s  Generated DivGO process code in HTML or JavaScript\n", "DIV Go");
}

static uint64_t read_le(const unsigned char *raw, size_t size)
{
    uint64_t value = 0;

    for (size_t i = 0; i < size; ++i)
        value |= (uint64_t)raw[i] << (8 * i);

    return value;
}

static int read_at(FILE *fp, long offset, unsigned char *buffer, size_t size)
{
    return fseek(fp, offset, SEEK_SET) == 0 && fread(buffer, 1, size, fp) == size;
}

static int contains_marker(FILE *fp, long limit, const char *marker)
{
    unsigned char buffer[4096];
    size_t length = strlen(marker);
    size_t kept = 0;

    if (fseek(fp, 0, SEEK_SET) != 0)
        return 0;

    while (limit > 0) {
        size_t available = sizeof buffer - kept;
        size_t wanted = limit < (long)available ? (size_t)limit : available;
        size_t count = fread(buffer + kept, 1, wanted, fp);
        size_t total = kept + count;

        if (count == 0)
            return 0;
        for (size_t i = 0; i + length <= total; ++i) {
            if (memcmp(buffer + i, marker, length) == 0)
                return 1;
        }

        /* Keep enough bytes to match a marker split across two reads. */
        kept = total < length ? total : length - 1;
        memmove(buffer, buffer + total - kept, kept);
        limit -= (long)count;
    }

    return 0;
}

static int read_gemix_executable(FILE *fp, long size)
{
    unsigned char dos[64];
    unsigned char pe[24];
    unsigned char section[40];
    unsigned char trailer[4];

    if (size < (long)sizeof dos ||
        !read_at(fp, 0, dos, sizeof dos) || memcmp(dos, "MZ", 2) != 0 ||
        !read_at(fp, size - (long)sizeof trailer, trailer, sizeof trailer))
        return 0;

    uint64_t pe_offset = read_le(dos + 0x3c, 4);
    uint64_t bytecode = read_le(trailer, sizeof trailer);
    if (bytecode >= (uint64_t)size - sizeof trailer ||
        pe_offset + sizeof pe > bytecode ||
        !read_at(fp, (long)pe_offset, pe, sizeof pe) || memcmp(pe, "PE\0\0", 4) != 0)
        return 0;

    uint64_t section_table = pe_offset + sizeof pe + read_le(pe + 20, 2);
    uint64_t sections = read_le(pe + 6, 2);
    if (section_table + sections * sizeof section > bytecode ||
        fseek(fp, (long)section_table, SEEK_SET) != 0)
        return 0;

    uint64_t runtime_end = 0;
    for (uint64_t i = 0; i < sections; ++i) {
        if (fread(section, 1, sizeof section, fp) != sizeof section)
            return 0;
        uint64_t end = read_le(section + 16, 4) + read_le(section + 20, 4);
        if (end > runtime_end)
            runtime_end = end;
    }

    return runtime_end == bytecode &&
           contains_marker(fp, (long)bytecode, "GemixApp") &&
           contains_marker(fp, (long)bytecode, "Erroneous bytecode format");
}

static int read_gemix_bytecode(FILE *fp, long size)
{
    unsigned char field[4];
    unsigned char module[15];
    int ch;

    if (fseek(fp, 0, SEEK_SET) != 0)
        return 0;
    ch = fgetc(fp);
    if (!isalpha(ch) && ch != '_')
        return 0;
    do {
        ch = fgetc(fp);
    } while (isalnum(ch) || ch == '_');
    if (ch != '\0' || fread(field, 1, sizeof field, fp) != sizeof field)
        return 0;

    /* GBC starts with a program name, then length-prefixed source names. */
    uint64_t sources = read_le(field, sizeof field);
    if (sources == 0)
        return 0;
    for (uint64_t i = 0; i < sources; ++i) {
        if (fread(field, 1, sizeof field, fp) != sizeof field)
            return 0;
        uint64_t length = read_le(field, sizeof field);
        long position = ftell(fp);
        if (position < 0 || position > size || length == 0 ||
            length > (uint64_t)(size - position) ||
            fseek(fp, (long)length, SEEK_CUR) != 0)
            return 0;
    }

    return fread(field, 1, sizeof field, fp) == sizeof field && read_le(field, 4) > 0 &&
           fread(field, 1, sizeof field, fp) == sizeof field && read_le(field, 4) == sizeof module &&
           fread(module, 1, sizeof module, fp) == sizeof module &&
           memcmp(module, "GMX_mod_stdmain", sizeof module) == 0 && fgetc(fp) != EOF;
}

static const char *read_divgo(FILE *fp, long size)
{
    if (!contains_marker(fp, size, "DivGO.functions.process(") ||
        !contains_marker(fp, size, "DivGO_padre") ||
        !contains_marker(fp, size, "this.process"))
        return NULL;

    if (contains_marker(fp, size, "<script")) {
        if (contains_marker(fp, size, "divGO-min.js") &&
            contains_marker(fp, size, "DivGO.app.start("))
            return "HTML";
        return NULL;
    }

    return "JS";
}

static enum div_engine read_div_dos(FILE *fp, long offset, uint64_t size)
{
    unsigned char header[32];
    unsigned char loader[sizeof DIV2_LOADER];

    if (size < sizeof header || fseek(fp, offset, SEEK_SET) != 0 ||
        fread(header, 1, sizeof header, fp) != sizeof header)
        return NO_DIV;

    if (size > DIV1_STUB_SIZE &&
        memcmp(header, "MZ\x73\x00\x12\x00", 6) == 0 &&
        memcmp(header + 0x1c, "DIV", 4) == 0)
        return DIV_1;

    if (size > DIV2_STUB_SIZE + DIV2_GAME_HEADER_SIZE &&
        memcmp(header, "MZ\x6a\x00\x02\x00", 6) == 0 &&
        fseek(fp, offset + DIV2_LOADER_OFFSET, SEEK_SET) == 0 &&
        fread(loader, 1, sizeof loader, fp) == sizeof loader &&
        memcmp(loader, DIV2_LOADER, sizeof loader) == 0)
        return DIV_2;

    return NO_DIV;
}

static enum div_engine read_div_companion(const char *filename)
{
    size_t stem = strlen(filename);

    if (stem >= 4 && filename[stem - 4] == '.' &&
        tolower((unsigned char)filename[stem - 3]) == 'e' &&
        tolower((unsigned char)filename[stem - 2]) == 'x' &&
        tolower((unsigned char)filename[stem - 1]) == 'e')
        stem -= 4;

    char *path = malloc(stem + sizeof ".dat");
    if (path == NULL)
        return NO_DIV;

    memcpy(path, filename, stem);
    memcpy(path + stem, ".dat", sizeof ".dat");
    struct stat info;
    int status = stat(path, &info);
    if (status != 0) {
        memcpy(path + stem, ".DAT", sizeof ".DAT");
        status = stat(path, &info);
    }

    FILE *fp = NULL;
    if (status == 0 && S_ISREG(info.st_mode))
        fp = fopen(path, "rb");
    free(path);
    if (fp == NULL)
        return NO_DIV;

    long size;
    enum div_engine engine = NO_DIV;
    if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) >= 0)
        engine = read_div_dos(fp, 0, (uint64_t)size);
    fclose(fp);
    return engine;
}

static int matches_div_runtime(FILE *fp, long size, enum div_engine companion)
{
    if (companion == DIV_2)
        return contains_marker(fp, size, "DIV2015 Run time library - version ");

    return companion == DIV_1 &&
           contains_marker(fp, size, "DIV32RUN Run time library - version ") &&
           contains_marker(fp, size, "DIV2015");
}

#ifndef _WIN32
static int decompress_upx(const char *filename, char *output)
{
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0)
        return 0;

    char *args[] = {"upx", "-d", "-o", output, "--", (char *)filename, NULL};
    pid_t child;
    int status = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO,
                                                  "/dev/null", O_WRONLY, 0);
    if (status == 0)
        status = posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
    if (status == 0)
        status = posix_spawnp(&child, args[0], &actions, NULL, args, environ);
    posix_spawn_file_actions_destroy(&actions);

    if (status == ENOENT)
        fprintf(stderr, "%s: upx is required to inspect the packed runtime\n", filename);
    if (status != 0)
        return 0;

    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    return waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int matches_packed_div_runtime(const char *filename, enum div_engine companion)
{
    char directory[PATH_MAX];
    char output[PATH_MAX];
    const char *tmpdir = getenv("TMPDIR");
    if (tmpdir == NULL || *tmpdir == '\0')
        tmpdir = "/tmp";

    int length = snprintf(directory, sizeof directory, "%s/dcbver-upx.XXXXXX", tmpdir);
    if (length < 0 || (size_t)length + sizeof "/runtime" > sizeof output ||
        mkdtemp(directory) == NULL)
        return 0;

    memcpy(output, directory, (size_t)length);
    memcpy(output + length, "/runtime", sizeof "/runtime");
    int matches = 0;
    if (decompress_upx(filename, output)) {
        FILE *fp = fopen(output, "rb");
        if (fp != NULL) {
            long size;
            if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) >= 0)
                matches = matches_div_runtime(fp, size, companion);
            fclose(fp);
        }
    }

    unlink(output);
    rmdir(directory);
    return matches;
}
#endif

static enum div_engine read_div_executable(FILE *fp, long size, const char *filename)
{
    unsigned char trailer[10];

    /* DIV DX appends the game, its data, and their sizes to the runtime. */
    if (size > (long)sizeof trailer &&
        fseek(fp, -(long)sizeof trailer, SEEK_END) == 0 &&
        fread(trailer, 1, sizeof trailer, fp) == sizeof trailer &&
        memcmp(trailer + 8, "DX", 2) == 0) {
        uint64_t game_size = read_le(trailer, 4);
        uint64_t data_size = read_le(trailer + 4, 4);
        long trailer_offset = size - (long)sizeof trailer;

        if (game_size + data_size < (uint64_t)trailer_offset &&
            read_div_dos(fp, trailer_offset - (long)(game_size + data_size),
                         game_size) == DIV_2)
            return DIV_DX;
    }

    enum div_engine engine = read_div_dos(fp, 0, (uint64_t)size);
    if (engine != NO_DIV)
        return engine;

    unsigned char header[4];
    if (!read_at(fp, 0, header, sizeof header) ||
        (memcmp(header, "\x7f" "ELF", 4) != 0 && memcmp(header, "MZ", 2) != 0))
        return NO_DIV;

    enum div_engine companion = read_div_companion(filename);
    if (matches_div_runtime(fp, size, companion))
        return DIV_DX;

#ifndef _WIN32
    if (companion != NO_DIV && contains_marker(fp, size, "UPX!") &&
        matches_packed_div_runtime(filename, companion))
        return DIV_DX;
#endif

    return NO_DIV;
}

static void print_bytecode(const char *format, const unsigned char *header,
                           const unsigned char *raw, size_t size, int embedded,
                           const char *runtime_engine)
{
    const char *separator = "";
    uint32_t version = (uint32_t)read_le(raw, sizeof version);

    puts(embedded ? "EXE" : format);
    if (embedded)
        printf("bytecode: %s\n", format);
    printf("version: %u.%02u  (0x%04X)\n",
           (version >> 8) & 0xFF, version & 0xFF, version);
    printf("engine: ");
    if (runtime_engine != NULL) {
        puts(runtime_engine);
        return;
    }

    for (size_t i = 0; i < sizeof engines / sizeof engines[0]; ++i) {
        size_t version_size = engines[i].version_size;
        if ((embedded ? size == version_size : size >= version_size) &&
            memcmp(header, engines[i].magic, sizeof engines[i].magic) == 0 &&
            read_le(raw, version_size) == engines[i].version) {
            printf("%s%s", separator, engines[i].engine);
            separator = " or ";
        }
    }

    if (*separator == '\0')
        printf("Unknown");
    putchar('\n');
}

static const char *dcb_format(const unsigned char *header)
{
    if (memcmp(header, DCB_MAGIC, 8) == 0)
        return "DCB";
    if (memcmp(header, DCL_MAGIC, 8) == 0)
        return "DCL";
    if (memcmp(header, DC3_MAGIC, 8) == 0)
        return "DC3";
    if (memcmp(header, DL3_MAGIC, 8) == 0)
        return "DL3";
    return NULL;
}

static int print_embedded_bytecode(FILE *fp, long size)
{
    static const struct {
        const char *magic;
        const char *bytecode_magic;
        size_t offset_size;
    } layouts[] = {
        { DCB_STUB_MAGIC, DCB_MAGIC, 4 },
        { DCB_STUB_MAGIC, DCB_MAGIC, 8 },
        { DC3_STUB_MAGIC, DC3_MAGIC, 8 },
    };
    unsigned char trailer[sizeof DCB_STUB_MAGIC + 8];
    unsigned char bytecode[16];

    for (size_t i = 0; i < sizeof layouts / sizeof layouts[0]; ++i) {
        size_t offset_size = layouts[i].offset_size;
        size_t trailer_size = sizeof DCB_STUB_MAGIC + offset_size;
        size_t header_size = 8 + offset_size;
        long trailer_offset = size - (long)trailer_size;

        if (trailer_offset <= (long)header_size ||
            !read_at(fp, trailer_offset, trailer, trailer_size) ||
            memcmp(trailer, layouts[i].magic, sizeof DCB_STUB_MAGIC) != 0)
            continue;

        /* These stub layouts use the same width for the offset and version. */
        uint64_t offset = read_le(trailer + sizeof DCB_STUB_MAGIC, offset_size);
        if (offset == 0 || offset > (uint64_t)trailer_offset - header_size ||
            (offset_size == 4 && offset > INT32_MAX) ||
            !read_at(fp, (long)offset, bytecode, header_size) ||
            memcmp(bytecode, layouts[i].bytecode_magic, 8) != 0)
            continue;

        const char *runtime_engine = NULL;
        if (offset_size == 4 && read_le(bytecode + 8, offset_size) == 0x0710) {
            int bennu = contains_marker(fp, (long)offset, "Bennu Game Development Interpreter\n");
            int pixtudio = contains_marker(fp, (long)offset, "Pixtudio comes with ABSOLUTELY NO WARRANTY;");

            if (bennu != pixtudio)
                runtime_engine = bennu ? "BennuGD" : "PixTudio";
        }

        print_bytecode(dcb_format(bytecode), bytecode, bytecode + 8, offset_size, 1,
                       runtime_engine);
        return 1;
    }

    return 0;
}

static int print_other_format(FILE *fp, const char *filename)
{
    long size;

    if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0)
        return 0;

    if (print_embedded_bytecode(fp, size))
        return 1;

    enum div_engine engine = read_div_executable(fp, size, filename);
    if (engine != NO_DIV) {
        printf("EXE\nengine: %s\n", div_names[engine]);
        return 1;
    }
    if (read_gemix_executable(fp, size)) {
        printf("EXE\nengine: Gemix\n");
        return 1;
    }
    if (read_gemix_bytecode(fp, size)) {
        printf("GBC\nengine: Gemix\n");
        return 1;
    }

    const char *format = read_divgo(fp, size);
    if (format == NULL)
        return 0;

    printf("%s\nengine: DIV Go\n", format);
    return 1;
}

int main(int argc, char **argv)
{
    unsigned char header[8];
    unsigned char raw[8];
    size_t version_size;
    const char *filename = NULL;
    int show_headers = 0;
    int arg;
    FILE *fp;

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        printf("Usage:\n"
               "  %s FILE             Identify the file and show its version when available.\n"
               "  %s --headers        List known headers and file markers.\n"
               "  %s --headers FILE   List known headers, then identify the file.\n"
               "  %s --help           Show this help.\n",
               argv[0], argv[0], argv[0], argv[0]);
        return 0;
    }

    for (arg = 1; arg < argc; ++arg) {
        if (strcmp(argv[arg], "--headers") == 0) {
            if (show_headers)
                break;
            show_headers = 1;
        } else {
            if (filename != NULL)
                break;
            filename = argv[arg];
        }
    }

    if (arg != argc || argc == 1) {
        fprintf(stderr, "usage: %s [--headers] [file]\nTry '%s --help' for examples.\n",
                argv[0], argv[0]);
        return 1;
    }

    if (show_headers)
        print_headers();
    if (filename == NULL)
        return 0;
    if (show_headers)
        putchar('\n');

    fp = fopen(filename, "rb");
    if (!fp) {
        perror(filename);
        return 1;
    }

    if (fread(header, 1, sizeof header, fp) != sizeof header ||
        (version_size = fread(raw, 1, sizeof raw, fp)) < sizeof(uint32_t)) {
        fprintf(stderr, "%s: file too short\n", filename);
        fclose(fp);
        return 1;
    }
    const char *format = dcb_format(header);
    if (format == NULL) {
        int recognized = print_other_format(fp, filename);
        fclose(fp);
        if (recognized)
            return 0;
        fprintf(stderr, "%s: file format not recognized\n", filename);
        return 1;
    }
    fclose(fp);

    print_bytecode(format, header, raw, version_size, 0, NULL);
    return 0;
}
