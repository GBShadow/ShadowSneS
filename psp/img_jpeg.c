#include <setjmp.h>
#include "psp.h"
#include "jpeglib.h"

struct os9x_jpeg_error_mgr {
  struct jpeg_error_mgr pub;
  jmp_buf setjmp_buffer;
};

static void os9x_jpeg_error_exit(j_common_ptr cinfo) {
  struct os9x_jpeg_error_mgr *myerr = (struct os9x_jpeg_error_mgr *)cinfo->err;
  longjmp(myerr->setjmp_buffer, 1);
}

static int jpeg_decode_row_index(unsigned int scanline_before, int image_height) {
  if (image_height <= 0 || scanline_before >= (unsigned int)image_height)
    return -1;
  return (int)scanline_before;
}

static void jpeg_copy_scanline_rgb555(u16 *dst, int dst_width, const unsigned char *src, int src_width, int components) {
  int w = (src_width < dst_width) ? src_width : dst_width;
  int x;
  if (w <= 0) return;
  if (components >= 3) {
    for (x = 0; x < w; x++) {
      int off = x * components;
      dst[x] = (u16)(((src[off + 2] >> 3) << 10) | ((src[off + 1] >> 3) << 5) | ((src[off + 0] >> 3) << 0));
    }
  } else if (components == 1) {
    for (x = 0; x < w; x++) {
      u16 g = (u16)(src[x] >> 3);
      dst[x] = (u16)((g << 10) | (g << 5) | g);
    }
  }
}

/*
 * Sample routine for JPEG compression.  We assume that the target file name
 * and a compression quality factor are passed in.
 */
/* image buffer, 16bits ARGB */
int write_JPEG_file (const char * filename, int quality,u16 *image_buffer,int image_width,int image_height,int image_pitch) {
  struct jpeg_compress_struct cinfo;
  struct os9x_jpeg_error_mgr jerr;
  FILE * outfile;		/* target file */
  JSAMPROW volatile row_pointer = NULL;	/* pointer to JSAMPLE row[s] */
  int row_stride;		/* physical row width in image buffer */

  if (image_width <= 0 || image_height <= 0 || !image_buffer || !filename) {
    return 1;
  }

  /* Open output file before initializing compressor/setjmp. */
  if ((outfile = fopen(filename, "wb")) == NULL) {
    return 1;
  }

  /* Step 1: allocate and initialize JPEG compression object */
  cinfo.err = jpeg_std_error(&jerr.pub);
  jerr.pub.error_exit = os9x_jpeg_error_exit;
  if (setjmp(jerr.setjmp_buffer)) {
    if (row_pointer) free((void *)row_pointer);
    jpeg_destroy_compress(&cinfo);
    fclose(outfile);
    return 1;
  }
  jpeg_create_compress(&cinfo);

  /* Step 2: specify data destination */
  jpeg_stdio_dest(&cinfo, outfile);

  /* Step 3: set parameters for compression */
  cinfo.image_width = image_width;
  cinfo.image_height = image_height;
  cinfo.input_components = 3;
  cinfo.in_color_space = JCS_RGB;
  jpeg_set_defaults(&cinfo);
  jpeg_set_quality(&cinfo, quality, TRUE /* limit to baseline-JPEG values */);

  /* Step 4: Start compressor */
  jpeg_start_compress(&cinfo, TRUE);

  /* Step 5: write scanlines */
  row_stride = image_pitch; //16bit ABRG

  row_pointer = (JSAMPROW)malloc((size_t)image_width * 3);
  if (!row_pointer) {
    jpeg_destroy_compress(&cinfo);
    fclose(outfile);
    return 1;
  }
  while (cinfo.next_scanline < cinfo.image_height) {
    JSAMPROW row = (JSAMPROW)row_pointer;
    int x;
    for (x=0;x<image_width;x++) {
      row[x*3+0]=((image_buffer[cinfo.next_scanline * row_stride + x]>>0)&31)<<3;
      row[x*3+1]=((image_buffer[cinfo.next_scanline * row_stride + x]>>5)&31)<<3;
      row[x*3+2]=((image_buffer[cinfo.next_scanline * row_stride + x]>>10)&31)<<3;
    }
    (void) jpeg_write_scanlines(&cinfo, &row, 1);
  }

  free((void *)row_pointer);
  row_pointer = NULL;

  /* Step 6: Finish compression */
  jpeg_finish_compress(&cinfo);
  fclose(outfile);

  /* Step 7: release JPEG compression object */
  jpeg_destroy_compress(&cinfo);

  return 0;
}


int read_JPEG_file (const char * filename,u16 *image_buffer,int image_width,int image_height,int image_pitch,int *height) {
  struct jpeg_decompress_struct cinfo;
  struct os9x_jpeg_error_mgr jerr;
  FILE * infile;		/* source file */
  JSAMPARRAY buffer;		/* Output row buffer */
  int row_stride;		/* physical row width in output buffer */

  if (!filename || !image_buffer || !height || image_width <= 0 || image_height <= 0) {
    return 0;
  }

  if ((infile = fopen(filename, "rb")) == NULL) {
    return 0;
  }

  /* Step 1: set up custom setjmp error handler and decompress object */
  cinfo.err = jpeg_std_error(&jerr.pub);
  jerr.pub.error_exit = os9x_jpeg_error_exit;
  if (setjmp(jerr.setjmp_buffer)) {
    jpeg_destroy_decompress(&cinfo);
    fclose(infile);
    return 0;
  }

  jpeg_create_decompress(&cinfo);

  /* Step 2: specify data source */
  jpeg_stdio_src(&cinfo, infile);

  /* Step 3: read file parameters */
  (void) jpeg_read_header(&cinfo, TRUE);

  /* Step 4 & 5: Start decompressor */
  (void) jpeg_start_decompress(&cinfo);

  if (cinfo.output_width > (JDIMENSION)image_width ||
      cinfo.output_height > (JDIMENSION)image_height ||
      (cinfo.output_components != 1 && cinfo.output_components != 3)) {
    jpeg_destroy_decompress(&cinfo);
    fclose(infile);
    return 0;
  }
  *height = (int)cinfo.output_height;

  row_stride = (int)cinfo.output_width * cinfo.output_components;
  buffer = (*cinfo.mem->alloc_sarray)
		((j_common_ptr) &cinfo, JPOOL_IMAGE, row_stride, 1);

  /* Step 6: read scanlines, capturing row index BEFORE libjpeg increments output_scanline */
  while (cinfo.output_scanline < cinfo.output_height) {
    int row = jpeg_decode_row_index(cinfo.output_scanline, image_height);
    if (jpeg_read_scanlines(&cinfo, buffer, 1) != 1) {
      break;
    }
    if (row >= 0) {
      jpeg_copy_scanline_rgb555(image_buffer + row * image_pitch, image_width,
                                buffer[0], (int)cinfo.output_width, cinfo.output_components);
    }
  }

  /* Step 7: Finish decompression only after scanlines are consumed */
  if (cinfo.output_scanline >= cinfo.output_height) {
    (void) jpeg_finish_decompress(&cinfo);
  }

  /* Step 8: Release JPEG decompression object */
  jpeg_destroy_decompress(&cinfo);
  fclose(infile);

  return 1;
}
