#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define DCB_MAGIC "dcb\x0d\x0a\x1f\x00\x00"
#define DCL_MAGIC "dcl\x0d\x0a\x1f\x00\x00"

int main(int argc, char **argv)
{
    unsigned char header[8];
    unsigned char raw[4];
    uint32_t version;
    FILE *fp;

    if (argc != 2) {
        fprintf(stderr, "usage: %s file.dcb\n", argv[0]);
        return 1;
    }

    fp = fopen(argv[1], "rb");
    if (!fp) {
        perror(argv[1]);
        return 1;
    }

    if (fread(header, 1, 8, fp) != 8 || fread(raw, 1, 4, fp) != 4) {
        fprintf(stderr, "%s: file too short\n", argv[1]);
        fclose(fp);
        return 1;
    }
    fclose(fp);

    if (memcmp(header, DCB_MAGIC, 8) != 0 && memcmp(header, DCL_MAGIC, 8) != 0) {
        fprintf(stderr, "%s: not a valid DCB/DCL\n", argv[1]);
        return 1;
    }

    version = (uint32_t)raw[0]
            | ((uint32_t)raw[1] << 8)
            | ((uint32_t)raw[2] << 16)
            | ((uint32_t)raw[3] << 24);

    printf("%s\n", memcmp(header, DCL_MAGIC, 8) == 0 ? "DCL" : "DCB");
    printf("version: %u.%02u  (0x%04X)\n",
           (version >> 8) & 0xFF, version & 0xFF, version);
    return 0;
}
