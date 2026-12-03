#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <tiffio.h>
#include <io.h>
#include <fcntl.h>
static tmsize_t read_proc(thandle_t handle, void *buffer, tmsize_t size)
{
    return (tmsize_t)fread(buffer, 1, (size_t)size, (FILE *)handle);
}

static tmsize_t write_proc(thandle_t handle, void *buffer, tmsize_t size)
{
    (void)handle;
    (void)buffer;
    (void)size;
    return 0;
}

static toff_t seek_proc(thandle_t handle, toff_t offset, int whence)
{
    FILE *file = (FILE *)handle;

    if (_fseeki64(file, (__int64)offset, whence) != 0)
        return (toff_t)-1;

    return (toff_t)_ftelli64(file);
}

static int close_proc(thandle_t handle)
{
    (void)handle;
    return 0;
}

static toff_t size_proc(thandle_t handle)
{
    FILE *file = (FILE *)handle;
    __int64 current = _ftelli64(file);

    if (current < 0 || _fseeki64(file, 0, SEEK_END) != 0)
        return 0;

    __int64 size = _ftelli64(file);
    _fseeki64(file, current, SEEK_SET);

    return size < 0 ? 0 : (toff_t)size;
}

static int map_proc(thandle_t handle, void **base, toff_t *size)
{
    (void)handle;
    (void)base;
    (void)size;
    return 0;
}

static void unmap_proc(thandle_t handle, void *base, toff_t size)
{
    (void)handle;
    (void)base;
    (void)size;
}
int main(void)
{
    setmode(_fileno(stdin), _O_BINARY);
    setmode(_fileno(stdout), _O_BINARY);

    TIFF *tif = TIFFClientOpen(
        "stdin",
        "r",
        stdin,
        read_proc,
        write_proc,
        seek_proc,
        close_proc,
        size_proc,
        map_proc,
        unmap_proc
    );

    if (tif == NULL)
    {
        fprintf(stderr, "TIFF girdisi acilamadi.\n");
        return 1;
    }

       uint32_t width, height;
    uint16_t bits, samples, planar, photometric;

    TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width);
    TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height);
    TIFFGetFieldDefaulted(tif, TIFFTAG_BITSPERSAMPLE, &bits);
    TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLESPERPIXEL, &samples);
    TIFFGetFieldDefaulted(tif, TIFFTAG_PLANARCONFIG, &planar);
    TIFFGetFieldDefaulted(tif, TIFFTAG_PHOTOMETRIC, &photometric);

    if (bits != 8 || samples != 1 ||
        planar != PLANARCONFIG_CONTIG ||
        (photometric != PHOTOMETRIC_MINISBLACK &&
         photometric != PHOTOMETRIC_MINISWHITE))
    {
        fprintf(stderr, "Desteklenmeyen TIFF formati.\n");
        TIFFClose(tif);
        return 1;
    }

    tsize_t scanline_size = TIFFScanlineSize(tif);
    unsigned char *buffer = (unsigned char *)_TIFFmalloc(scanline_size);

    if (buffer == NULL || scanline_size < width)
    {
        fprintf(stderr, "Bellek ayrilamadi veya satir boyutu hatali.\n");
        if (buffer != NULL)
            _TIFFfree(buffer);
        TIFFClose(tif);
        return 1;
    }

    for (uint32_t row = 0; row < height; row++)
    {
        if (TIFFReadScanline(tif, buffer, row, 0) < 0)
        {
            fprintf(stderr, "TIFF satiri okunamadi.\n");
            _TIFFfree(buffer);
            TIFFClose(tif);
            return 1;
        }

        if (photometric == PHOTOMETRIC_MINISWHITE)
        {
            for (uint32_t col = 0; col < width; col++)
                buffer[col] = 255 - buffer[col];
        }

        if (fwrite(buffer, 1, width, stdout) != width)
        {
            fprintf(stderr, "Cikti yazilamadi.\n");
            _TIFFfree(buffer);
            TIFFClose(tif);
            return 1;
        }
    }

    _TIFFfree(buffer);
    TIFFClose(tif);

    return 0;
}