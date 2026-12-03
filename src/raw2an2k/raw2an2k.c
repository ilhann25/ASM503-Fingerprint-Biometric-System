
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <an2k.h>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

static int add_field(RECORD *record, int id, const char *value)
{
    FIELD *field = NULL;
    int ret;

    ret = value2field(&field, TYPE_1_ID, id, value);
    if (ret != 0)
        return ret;

    ret = append_ANSI_NIST_record(record, field);

    if (ret != 0)
        free_ANSI_NIST_field(field);

    return ret;
}

static int add_cnt_subfield(FIELD *field,
                            const char *record_type,
                            const char *id)
{
    SUBFIELD *subfield = NULL;
    ITEM *item = NULL;
    int ret;

    ret = alloc_ANSI_NIST_subfield(&subfield);
    if (ret != 0)
        return ret;

    ret = value2item(&item, record_type);
    if (ret != 0)
        goto error;

    ret = append_ANSI_NIST_subfield(subfield, item);
    if (ret != 0) {
        free_ANSI_NIST_item(item);
        item = NULL;
        goto error;
    }
    item = NULL;

    ret = value2item(&item, id);
    if (ret != 0)
        goto error;

    ret = append_ANSI_NIST_subfield(subfield, item);
    if (ret != 0) {
        free_ANSI_NIST_item(item);
        item = NULL;
        goto error;
    }
    item = NULL;

    ret = append_ANSI_NIST_field(field, subfield);
    if (ret != 0)
        goto error;

    return 0;

error:
    if (item != NULL)
        free_ANSI_NIST_item(item);

    if (subfield != NULL)
        free_ANSI_NIST_subfield(subfield);

    return ret;
}

static int add_cnt_field(RECORD *record)
{
    FIELD *field = NULL;
    int ret;

    ret = new_ANSI_NIST_field(&field, TYPE_1_ID, CNT_ID);
    if (ret != 0)
        return ret;

    ret = add_cnt_subfield(field, "1", "00");
    if (ret != 0)
        goto error;

    ret = add_cnt_subfield(field, "14", "00");
    if (ret != 0)
        goto error;

    ret = append_ANSI_NIST_record(record, field);
    if (ret != 0)
        goto error;

    return 0;

error:
    if (field != NULL)
        free_ANSI_NIST_field(field);

    return ret;
}

static int create_type1(RECORD **out, char *date)
{
    RECORD *record = NULL;
    int ret;

    ret = new_ANSI_NIST_record(&record, TYPE_1_ID);
    if (ret != 0)
        return ret;

    if ((ret = add_field(record, LEN_ID, "0")) != 0)
        goto error;

    if ((ret = add_field(record, VER_ID, "0400")) != 0)
        goto error;

    if ((ret = add_cnt_field(record)) != 0)
        goto error;

    if ((ret = add_field(record, TOT_ID, "000")) != 0)
        goto error;

    if ((ret = add_field(record, DAT_ID, date)) != 0)
        goto error;

    if ((ret = add_field(record, DAI_ID, "0000")) != 0)
        goto error;

    if ((ret = add_field(record, ORI_ID, "0000")) != 0)
        goto error;

    if ((ret = add_field(record, TCN_ID, "00000000")) != 0)
        goto error;

    if ((ret = add_field(record, NSR_ID, "19.69")) != 0)
        goto error;

    if ((ret = add_field(record, NTR_ID, "19.69")) != 0)
        goto error;

    *out = record;
    return 0;

error:
    free_ANSI_NIST_record(record);
    return ret;
}

static int parse_dimension(const char *arg, int *value)
{
    char *end;
    long number = strtol(arg, &end, 10);

    if (arg[0] == '\0' || *end != '\0' ||
        number <= 0 || number > INT_MAX)
        return -1;

    *value = (int)number;
    return 0;
}

int main(int argc, char *argv[])
{
    int width = 0;
    int height = 0;
    int ret;
    int i;

    size_t image_size;
    unsigned char *image = NULL;
    unsigned char extra;

    char *date = NULL;

    ANSI_NIST *ansi_nist = NULL;
    RECORD *type1 = NULL;
    RECORD *type14 = NULL;

#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    for (i = 1; i < argc; i++) {
        if ((!strcmp(argv[i], "-w") ||
             !strcmp(argv[i], "--width")) && i + 1 < argc) {

            if (parse_dimension(argv[++i], &width) != 0) {
                fprintf(stderr, "Gecersiz genislik.\n");
                return 1;
            }
        }
        else if ((!strcmp(argv[i], "-h") ||
                  !strcmp(argv[i], "--height")) && i + 1 < argc) {

            if (parse_dimension(argv[++i], &height) != 0) {
                fprintf(stderr, "Gecersiz yukseklik.\n");
                return 1;
            }
        }
        else {
            fprintf(stderr,
                    "Kullanim: raw2an2k -w genislik -h yukseklik\n");
            return 1;
        }
    }

    if (width == 0 || height == 0) {
        fprintf(stderr, "Genislik ve yukseklik belirtilmelidir.\n");
        return 1;
    }

    if ((size_t)width > SIZE_MAX / (size_t)height) {
        fprintf(stderr, "Goruntu boyutu cok buyuk.\n");
        return 1;
    }

    image_size = (size_t)width * (size_t)height;

    if (image_size > INT_MAX) {
        fprintf(stderr, "Goruntu boyutu NBIS sinirini asiyor.\n");
        return 1;
    }

    image = malloc(image_size);
    if (image == NULL) {
        fprintf(stderr, "Bellek ayrilamadi.\n");
        return 1;
    }

    if (fread(image, 1, image_size, stdin) != image_size) {
        fprintf(stderr, "RAW dosyasi eksik veya okunamadi.\n");
        free(image);
        return 1;
    }

    if (fread(&extra, 1, 1, stdin) != 0) {
        fprintf(stderr, "RAW dosyasinda fazla veri var.\n");
        free(image);
        return 1;
    }

    ret = alloc_ANSI_NIST(&ansi_nist);
    if (ret != 0)
        goto cleanup;

    ansi_nist->version = VERSION_0400;

    ret = get_ANSI_NIST_date(&date);
    if (ret != 0)
        goto cleanup;

    ret = create_type1(&type1, date);
    if (ret != 0)
        goto cleanup;

    ret = update_ANSI_NIST(ansi_nist, type1);
    if (ret != 0)
        goto cleanup;

    type1 = NULL;

ret = image2type_14(
        &type14,
        image,
        (int)image_size,
        width,
        height,
        8,
        19.685,
        COMP_NONE,
        8,
        8,
        "000000000"
    );

    if (ret != 0)
        goto cleanup;

    ret = update_ANSI_NIST(ansi_nist, type14);
    if (ret != 0)
        goto cleanup;

    type14 = NULL;

    ret = update_ANSI_NIST_record_LENs(ansi_nist);
    if (ret != 0)
        goto cleanup;

    ret = write_ANSI_NIST(stdout, ansi_nist);
    if (ret != 0)
        goto cleanup;

    free(image);
    free(date);
    free_ANSI_NIST(ansi_nist);

    return 0;

cleanup:
    fprintf(stderr, "raw2an2k islemi basarisiz. Hata kodu: %d\n", ret);

    free(image);

    if (date != NULL)
        free(date);

    if (type1 != NULL)
        free_ANSI_NIST_record(type1);

    if (type14 != NULL)
        free_ANSI_NIST_record(type14);

    if (ansi_nist != NULL)
        free_ANSI_NIST(ansi_nist);

    return 1;
}
