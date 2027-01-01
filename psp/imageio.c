
//#include <png.h>
//#include <unistd.h>
//#include <fcntl.h>
//#include <sys/stat.h>
//#include <malloc.h>
#include <stdio.h>
#include "psp.h"
#include "imageio.h"

typedef unsigned char BYTE;
typedef unsigned DWORD;
typedef int LONG;
typedef unsigned short WORD;

typedef struct tagRGBQUAD {
	BYTE	rgbBlue;
	BYTE	rgbGreen;
	BYTE	rgbRed;
	BYTE	rgbReserved;
} RGBQUAD,*LPRGBQUAD;

typedef struct tagBITMAPFILEHEADER {
	WORD	bfType;
	DWORD	bfSize;
	WORD	bfReserved1;
	WORD	bfReserved2;
	DWORD	bfOffBits;
} BITMAPFILEHEADER,*LPBITMAPFILEHEADER,*PBITMAPFILEHEADER;

typedef struct tagBITMAPINFOHEADER{
	DWORD	biSize;
	LONG	biWidth;
	LONG	biHeight;
	WORD	biPlanes;
	WORD	biBitCount;
	DWORD	biCompression;
	DWORD	biSizeImage;
	LONG	biXPelsPerMeter;
	LONG	biYPelsPerMeter;
	DWORD	biClrUsed;
	DWORD	biClrImportant;
} BITMAPINFOHEADER,*LPBITMAPINFOHEADER,*PBITMAPINFOHEADER;

static IMAGE* image_alloc(int width,int height,int bit)
{
	if (width <= 0 || height <= 0) return NULL;
	IMAGE* image = (IMAGE*)malloc(sizeof(IMAGE));
	if (!image) return NULL;
	image->width = width;
	image->height = height;
	image->bit = bit;
	int alloc_bit = (bit == 15) ? 16 : bit;
	int pitch = ((width * alloc_bit + 31) / 8) & -4;
	image->pixels = malloc((size_t)pitch * (size_t)height);
	if (!image->pixels) {
		free(image);
		return NULL;
	}
	if (alloc_bit <= 8) {
		image->n_palette = 1 << alloc_bit;
		image->palette = (COLOR*)malloc(sizeof(COLOR) * (size_t)image->n_palette);
		if (!image->palette) {
			free(image->pixels);
			free(image);
			return NULL;
		}
	} else {
		image->n_palette = 0;
		image->palette = NULL;
	}

	return image;
}

void image_free(IMAGE* image)
{
	if (!image) return;
	if (image->pixels) free(image->pixels);
	if (image->palette) free(image->palette);
	free(image);
}

static int bmp_header_valid(const BITMAPINFOHEADER *bi)
{
	if (bi->biCompression != 0) return 0;
	if (bi->biWidth <= 0 || bi->biWidth > 480) return 0;
	if (bi->biHeight <= 0 || bi->biHeight > 272) return 0;
	if (bi->biBitCount != 8 && bi->biBitCount != 24) return 0;
	return 1;
}

static int bmp_clamp_palette_count(DWORD biClrUsed, WORD biBitCount, int max_palette)
{
	int ncolor = (biClrUsed == 0) ? (1 << biBitCount) : (biClrUsed > 256U ? 256 : (int)biClrUsed);
	if (ncolor < 0) ncolor = 0;
	if (ncolor > 256) ncolor = 256;
	if (ncolor > max_palette) ncolor = max_palette;
	return ncolor;
}

IMAGE* load_bmp(FILE *fd)
{
	WORD bfType;
	struct {
		DWORD	bfSize;
		WORD	bfReserved1;
		WORD	bfReserved2;
		DWORD	bfOffBits;
	} bf;

	RGBQUAD rgbquad[256];

	BITMAPINFOHEADER bi;
	fread(&bfType,1,sizeof(bfType),fd);

	if (bfType != 'M'*256+'B') return NULL;
	fread(&bf,1,sizeof(bf),fd);
	fread(&bi,1,sizeof(bi),fd);
	
	if (!bmp_header_valid(&bi))
		return NULL;
	
	IMAGE *image = image_alloc(bi.biWidth,bi.biHeight,bi.biBitCount);
	if (!image)
		return NULL;
	int pitch = ((bi.biWidth * bi.biBitCount + 31)/8)&-4;
	//char *buffer = malloc(bi.biSizeImage);
	//image->pixels = buffer;
	char *buffer = image->pixels;

	if (bi.biBitCount<=8) {
		int ncolor = bmp_clamp_palette_count(bi.biClrUsed, bi.biBitCount, image->n_palette);
		fread(rgbquad,1,sizeof(RGBQUAD)*ncolor,fd);
		int i;
		for(i=0;i<ncolor;i++) {
			image->palette[i].r = rgbquad[i].rgbRed;
			image->palette[i].g = rgbquad[i].rgbGreen;
			image->palette[i].b = rgbquad[i].rgbBlue;
		}

	}

	fseek(fd,bf.bfOffBits,SEEK_SET);
	int x,y;
	switch(bi.biBitCount) {
	case 8:
		for(y=bi.biHeight-1;y>=0;y--) {
			fread(buffer + pitch*y,1, pitch,fd);
		}
		break;

	case 24:
		for(y=bi.biHeight-1;y>=0;y--) {
			fread(buffer + pitch*y,1, pitch,fd);
			char *p = buffer + pitch*y;
			for(x=0;x<bi.biWidth;x++) {
				int t = p[0]; p[0] = p[2]; p[2] = t;
				p+=3;
			}
		}
	}

	return image;
}

IMAGE* load_bmp_buffer(unsigned char *buff)
{
	int offset=0;
	WORD bfType;
	struct {
		DWORD	bfSize;
		WORD	bfReserved1;
		WORD	bfReserved2;
		DWORD	bfOffBits;
	} bf;

	RGBQUAD rgbquad[256];

	BITMAPINFOHEADER bi;
	//fread(&bfType,1,sizeof(bfType),fd);
	memcpy(&bfType,buff+offset,sizeof(bfType));
	offset+=sizeof(bfType);
	
	if (bfType != 'M'*256+'B') return NULL;
	//fread(&bf,1,sizeof(bf),fd);
	memcpy(&bf,buff+offset,sizeof(bf));
	offset+=sizeof(bf);
	
	//fread(&bi,1,sizeof(bi),fd);
	memcpy(&bi,buff+offset,sizeof(bi));
	offset+=sizeof(bi);
	
	if (!bmp_header_valid(&bi))
		return NULL;
	
	IMAGE *image = image_alloc(bi.biWidth,bi.biHeight,bi.biBitCount);
	if (!image)
		return NULL;
	int pitch = ((bi.biWidth * bi.biBitCount + 31)/8)&-4;
	//char *buffer = malloc(bi.biSizeImage);
	//image->pixels = buffer;
	char *buffer = image->pixels;

	if (bi.biBitCount<=8) {
		int ncolor = bmp_clamp_palette_count(bi.biClrUsed, bi.biBitCount, image->n_palette);
		//fread(rgbquad,1,sizeof(RGBQUAD)*ncolor,fd);
		memcpy(rgbquad,buff+offset,sizeof(RGBQUAD)*ncolor);
		offset+=sizeof(RGBQUAD)*ncolor;
		int i;
		for(i=0;i<ncolor;i++) {
			image->palette[i].r = rgbquad[i].rgbRed;
			image->palette[i].g = rgbquad[i].rgbGreen;
			image->palette[i].b = rgbquad[i].rgbBlue;
		}

	}

	//fseek(fd,bf.bfOffBits,SEEK_SET);
	offset=bf.bfOffBits;
	
	int x,y;
	switch(bi.biBitCount) {
	case 8:
		for(y=bi.biHeight-1;y>=0;y--) {
			//fread(buffer + pitch*y,1, pitch,fd);
			memcpy(buffer + pitch*y,buff+offset,pitch);
			offset+=pitch;
		}
		break;

	case 24:
		for(y=bi.biHeight-1;y>=0;y--) {
			//fread(buffer + pitch*y,1, pitch,fd);
			memcpy(buffer + pitch*y,buff+offset,pitch);
			offset+=pitch;
			
			char *p = buffer + pitch*y;
			for(x=0;x<bi.biWidth;x++) {
				int t = p[0]; p[0] = p[2]; p[2] = t;
				p+=3;
			}
		}
	}

	return image;
}
