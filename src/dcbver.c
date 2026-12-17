#include "dcbver.h"

#include <string.h>

static void print_headers(void)
{
    print_dcb_headers();
    printf("\n%-10s  %s\n", "Engine", "File marker");
    print_div_headers();
    print_dcb_stub_headers();
    print_gemix_headers();
    print_divgo_headers();
}

static int print_other_format(FILE *fp, const char *filename)
{
    long size;

    if (fseek(fp, 0, SEEK_END) != 0 || (size = ftell(fp)) < 0)
        return 0;

    return print_dcb_embedded(fp, size) ||
           print_div(fp, size, filename) ||
           print_gemix(fp, size) ||
           print_divgo(fp, size);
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
    int recognized = print_dcb_file(header, raw, version_size) || print_other_format(fp, filename);
    fclose(fp);
    if (recognized)
        return 0;

    fprintf(stderr, "%s: file format not recognized\n", filename);
    return 1;
}
