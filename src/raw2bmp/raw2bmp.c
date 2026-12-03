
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

static int add_text_field(RECORD *record, int field_id, const char *value)
{
    FIELD *field = NULL;
    int ret;

    ret = value2field(&field, TYPE_1_ID, field_id, value);
    if (ret != 0)
        return ret;

    ret = update_ANSI_NIST_record(record, field);
    if (ret != 0) {
        free_ANSI_NIST_field(field);
        return ret;
    }

    return 0;
}

static int add_cnt_field(RECORD *record)
{
    FIELD *field = NULL;
    SUBFIELD *subfield = NULL;
    ITEM *item = NULL;
    int ret;

    ret = new_ANSI_NIST_field(&field, TYPE_1_ID, CNT_ID);
    if (ret != 0)
        return ret;

    /* CNT ilk alt alan: toplam kayıt sayısı */
    ret = alloc_ANSI_NIST_subfield(&subfield);
    if (ret != 0)
        goto error;

    ret = value2item(&item, "1");
    if (ret != 0)
        goto error;

    ret = update_ANSI_NIST_subfield(subfield, item);
    if (ret != 0) {
        free_ANSI_NIST_item(item);
        goto error;
    }

    ret = update_ANSI_NIST_field(field, subfield);
    if (ret != 0) {
        free_ANSI_NIST_subfield(subfield);
        goto error;
    }

    /* İkinci alt alan: Type-14 ve kayıt kimliği */
    subfield = NULL;
    ret = alloc_ANSI_NIST_subfield(&subfield);
    if (ret != 0)
        goto error;

    ret = value2item(&item, "14");
    if (ret != 0)
        goto error;

    ret = update_ANSI_NIST_subfield(subfield, item);
    if (ret != 0) {
        free_ANSI_NIST_item(item);
        goto error;
    }

    item = NULL;
    ret = value2item(&item, "00");
    if (ret != 0)
        goto error;

    ret = update_ANSI_NIST_subfield(subfield, item);
    if (ret != 0) {
        free_ANSI_NIST_item(item);
        goto error;
    }

    ret = update_ANSI_NIST_field(field, subfield);
    if (ret != 0) {
        free_ANSI_NIST_subfield(subfield);
        goto error;
    }

    ret = update_ANSI_NIST_record(record, field);
    if (ret != 0) {
        free_ANSI_NIST_field(field);
        return ret;
    }

    return 0;

error:
    if (field != NULL)
        free_ANSI_NIST_field(field);

    return ret;
}

static int create_type1(RECORD **out_record, char *date)
{
    RECORD *record = NULL;
    int ret;

    ret = new_ANSI_NIST_record(&record, TYPE_1_ID);
    if (ret != 0)
        return ret;

    if ((ret = add_text_field(record, LEN_ID, "0")) != 0)
        goto error;

    if ((ret = add_text_field(record, VER_ID, "0400")) != 0)
        goto error;

    if ((ret = add_cnt_field(record)) != 0)
        goto error;

    /* TOT değeri daha sonra gerçek dosya uzunluğuyla güncellenecek. */
    if ((ret = add_text_field(record, TOT_ID, "0000000000")) != 0)
        goto error;

    if ((ret = add_text_field(record, DAT_ID, date)) != 0)
        goto error;

    if ((ret = add_text_field(record, PRY_ID, "0")) != 0)
        goto error;

    if ((ret = add_text_field(record, DAI_ID, "0000")) != 0)
        goto error;

    if ((ret = add_text_field(record, ORI_ID, "0000")) != 0)
        goto error;

    if ((ret = add_text_field(record, TCN_ID, "00000000")) != 0)
        goto error;

    *out_record = record;
    return 0;

error:
    free_ANSI_NIST_record(record);
    return ret;
}

static int parse_dimension(const char *arg, int *value)
{
    char *end;
    long number;

    number = strtol(arg, &end, 10);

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
    size_t image_size;
    unsigned char *image = NULL;
    unsigned char extra;
    char *date = NULL;
    char total_text[16];

    ANSI_NIST *ansi_nist = NULL;
    RECORD *type1 = NULL;
    RECORD *type14 = NULL;

    int i;
    int ret;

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
        fprintf(stderr,
                "Genislik ve yukseklik belirtilmelidir.\n");
        return 1;
    }

    if ((size_t)width > SIZE_MAX / (size_t)height) {
        fprintf(stderr, "Goruntu boyutu cok buyuk.\n");
        return 1;
    }

    image_size = (size_t)width * (size_t)height;

    image = (unsigned char *)malloc(image_size);
    if (image == NULL) {
        fprintf(stderr, "Goruntu icin bellek ayrilamadi.\n");
        return 1;
    }

    if (fread(image, 1, image_size, stdin) != image_size) {
        fprintf(stderr, "RAW dosyasi eksik veya okunamadi.\n");
        free(image);
        return 1;
    }

    if (fread(&extra, 1, 1, stdin) != 0) {
        fprintf(stderr, "RAW dosyasinda beklenmeyen fazla veri var.\n");
        free(image);
        return 1;
    }

    ret = alloc_ANSI_NIST(&ansi_nist);
    if (ret != 0) {
        fprintf(stderr, "ANSI/NIST bellek yapisi olusturulamadi.\n");
        free(image);
        return 1;
    }

    ansi_nist->version = VERSION_0400;

    ret = get_ANSI_NIST_date(&date);
    if (ret != 0) {
        fprintf(stderr, "Tarih bilgisi alinamadi.\n");
        goto cleanup;
    }

    ret = create_type1(&type1, date);
    if (ret != 0) {
        fprintf(stderr, "Type-1 kaydi olusturulamadi.\n");
        goto cleanup;
    }

    ret = update_ANSI_NIST(ansi_nist, type1);
    if (ret != 0) {
        fprintf(stderr, "Type-1 kaydi dosyaya eklenemedi.\n");
        goto cleanup;
    }
    type1 = NULL;

    ret = image2type_14(
        &type14,
        image,
        (int)image_size,
        width,
        height,
        0,
        19.685,
        COMP_NONE,
        0,
        0,
        "0"
    );

    if (ret != 0) {
        fprintf(stderr, "Type-14 goruntu kaydi olusturulamadi.\n");
        goto cleanup;
    }

    ret = update_ANSI_NIST(ansi_nist, type14);
    if (ret != 0) {
        fprintf(stderr, "Type-14 kaydi dosyaya eklenemedi.\n");
        goto cleanup;
    }
    type14 = NULL;

    ret = update_ANSI_NIST_record_LENs(ansi_nist);
    if (ret != 0) {
        fprintf(stderr, "Kayit uzunluklari guncellenemedi.\n");
        goto cleanup;
    }

    snprintf(total_text, sizeof(total_text), "%010d",
             ansi_nist->num_bytes);

    ret = substitute_ANSI_NIST_item(
        0, TOT_ID - 1, 0, 0, total_text, ansi_nist
    );

    if (ret != 0) {
        fprintf(stderr, "TOT alani guncellenemedi.\n");
        goto cleanup;
    }

    ret = update_ANSI_NIST_record_LENs(ansi_nist);
    if (ret != 0) {
        fprintf(stderr, "Son kayit uzunluklari guncellenemedi.\n");
        goto cleanup;
    }

    ret = write_ANSI_NIST(stdout, ansi_nist);
    if (ret != 0) {
        fprintf(stderr, "ANSI/NIST dosyasi yazilamadi.\n");
        goto cleanup;
    }

    free(image);
    free(date);
    free_ANSI_NIST(ansi_nist);

    return 0;

cleanup:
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
