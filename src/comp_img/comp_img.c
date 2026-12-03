
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <limits.h>

typedef struct {
    FILE *file;
    uint32_t width;
    uint32_t height;
    int top_down;
    uint32_t data_offset;
} BMPImage;

static uint16_t read_u16(const unsigned char *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_u32(const unsigned char *p)
{
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static int32_t read_i32(const unsigned char *p)
{
    return (int32_t)read_u32(p);
}

static int open_bmp(BMPImage *bmp, const char *filename)
{
    unsigned char header[54];
    uint32_t dib_size;
    int32_t width;
    int32_t height;

    bmp->file = fopen(filename, "rb");

    if (bmp->file == NULL) {
        fprintf(stderr, "Dosya acilamadi: %s\n", filename);
        return -1;
    }

    if (fread(header, 1, sizeof(header), bmp->file) != sizeof(header)) {
        fprintf(stderr, "BMP basligi okunamadi: %s\n", filename);
        fclose(bmp->file);
        return -1;
    }

    if (header[0] != 'B' || header[1] != 'M') {
        fprintf(stderr, "Gecerli bir BMP dosyasi degil: %s\n", filename);
        fclose(bmp->file);
        return -1;
    }

    bmp->data_offset = read_u32(header + 10);
    dib_size = read_u32(header + 14);
    width = read_i32(header + 18);
    height = read_i32(header + 22);

    if (dib_size < 40 || width <= 0 || height == 0 ||
        height == INT32_MIN ||
        read_u16(header + 26) != 1 ||
        read_u16(header + 28) != 8 ||
        read_u32(header + 30) != 0) {
        fprintf(stderr, "Desteklenmeyen BMP formati: %s\n", filename);
        fclose(bmp->file);
        return -1;
    }

    bmp->width = (uint32_t)width;
    bmp->height = (uint32_t)(height < 0 ? -height : height);
    bmp->top_down = (height < 0);

    if (bmp->data_offset < 14 + dib_size ||
        bmp->width > UINT32_MAX - 3 ||
        bmp->width > SIZE_MAX / bmp->height) {
        fprintf(stderr, "Gecersiz BMP boyutlari: %s\n", filename);
        fclose(bmp->file);
        return -1;
    }

    return 0;
}

static unsigned char *read_pixels(BMPImage *bmp)
{
    uint32_t stride = (bmp->width + 3) & ~3u;
    size_t image_size = (size_t)bmp->width * bmp->height;
    unsigned char *pixels;
    unsigned char *row;
    uint32_t y;

    pixels = malloc(image_size);
    row = malloc(stride);

    if (pixels == NULL || row == NULL) {
        fprintf(stderr, "Bellek ayrilamadi.\n");
        free(pixels);
        free(row);
        return NULL;
    }

    if (fseek(bmp->file, (long)bmp->data_offset, SEEK_SET) != 0) {
        fprintf(stderr, "BMP piksel alanina erisilemedi.\n");
        free(pixels);
        free(row);
        return NULL;
    }

    for (y = 0; y < bmp->height; y++) {
        uint32_t target_y = bmp->top_down ? y : bmp->height - 1 - y;

        if (fread(row, 1, stride, bmp->file) != stride) {
            fprintf(stderr, "BMP piksel verisi eksik.\n");
            free(pixels);
            free(row);
            return NULL;
        }

        for (uint32_t x = 0; x < bmp->width; x++) {
            pixels[(size_t)target_y * bmp->width + x] = row[x];
        }
    }

    free(row);
    return pixels;
}

int main(int argc, char *argv[])
{
    BMPImage image1 = {0};
    BMPImage image2 = {0};
    unsigned char *pixels1;
    unsigned char *pixels2;
    uint64_t total_difference = 0;
    unsigned int max_difference = 0;
    size_t pixel_count;
    size_t i;

    if (argc != 3) {
        fprintf(stderr, "Kullanim: %s <birinci.bmp> <ikinci.bmp>\n", argv[0]);
        return 1;
    }

    if (open_bmp(&image1, argv[1]) != 0) {
        return 1;
    }

    if (open_bmp(&image2, argv[2]) != 0) {
        fclose(image1.file);
        return 1;
    }

    if (image1.width != image2.width ||
        image1.height != image2.height) {
        fprintf(stderr, "Goruntulerin boyutlari ayni degil.\n");
        fclose(image1.file);
        fclose(image2.file);
        return 1;
    }

    pixels1 = read_pixels(&image1);
    pixels2 = read_pixels(&image2);

    fclose(image1.file);
    fclose(image2.file);

    if (pixels1 == NULL || pixels2 == NULL) {
        free(pixels1);
        free(pixels2);
        return 1;
    }

    pixel_count = (size_t)image1.width * image1.height;

    for (i = 0; i < pixel_count; i++) {
        unsigned int difference =
            pixels1[i] > pixels2[i]
            ? pixels1[i] - pixels2[i]
            : pixels2[i] - pixels1[i];

        total_difference += difference;

        if (difference > max_difference) {
            max_difference = difference;
        }
    }

    printf("Goruntu boyutu: %u x %u\n",
           image1.width, image1.height);
    printf("Toplam mutlak piksel farki: %" PRIu64 "\n",
           total_difference);
    printf("Maksimum piksel farki: %u\n", max_difference);

    free(pixels1);
    free(pixels2);

    return 0;
}
