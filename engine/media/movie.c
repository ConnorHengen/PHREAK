#include "movie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MINIMP4_IMPLEMENTATION
#include "minimp4.h"
#include "h264bsd_decoder.h"

struct Movie {
  FILE *file;
  MP4D_demux_t mp4;
  storage_t decoder;
  unsigned track, sample;
  unsigned char *packet;
  size_t capacity;
  int opened, initialized;
};
static int readAt(int64_t offset, void *buffer, size_t bytes, void *opaque) {
  FILE *f = (FILE *)opaque;
  return offset < 0 || offset > 2147483647 ||
         fseek(f, (long)offset, SEEK_SET) ||
         fread(buffer, 1, bytes, f) != bytes;
}
void movieClose(Movie *m) {
  if (!m)
    return;
  if (m->initialized)
    h264bsdShutdown(&m->decoder);
  if (m->opened)
    MP4D_close(&m->mp4);
  if (m->file)
    fclose(m->file);
  free(m->packet);
  free(m);
}
static int decode(Movie *m, unsigned char *data, unsigned bytes) {
  for (int i = 0; i < 3; i++) {
    unsigned used = 0;
    unsigned result = h264bsdDecode(&m->decoder, data, bytes, m->sample, &used);
    if (result >= H264BSD_ERROR)
      return 0;
    if (used)
      return 1;
    if (result != H264BSD_HDRS_RDY)
      return 0;
  }
  return 0;
}
Movie *movieOpen(const char *path) {
  Movie *m = calloc(1, sizeof *m);
  if (!m)
    return NULL;
  m->file = fopen(path, "rb");
  if (!m->file || fseek(m->file, 0, SEEK_END))
    goto fail;
  long len = ftell(m->file);
  if (len < 16 || len > 2147483647)
    goto fail;
  m->opened = MP4D_open(&m->mp4, readAt, m->file, len);
  if (!m->opened)
    goto fail;
  for (; m->track < m->mp4.track_count; m->track++)
    if (m->mp4.track[m->track].object_type_indication == MP4_OBJECT_TYPE_AVC)
      break;
  if (m->track == m->mp4.track_count || !m->mp4.track[m->track].timescale ||
      h264bsdInit(&m->decoder, 1))
    goto fail;
  m->initialized = 1;
  for (int i = 0; i < 2; i++) {
    int size = 0;
    const void *src = i ? MP4D_read_pps(&m->mp4, m->track, 0, &size)
                        : MP4D_read_sps(&m->mp4, m->track, 0, &size);
    if (!src || size <= 0 || size > 65535)
      goto fail;
    unsigned char *data = calloc(1, size + 16);
    if (!data)
      goto fail;
    memcpy(data, src, size);
    int ok = decode(m, data, size);
    free(data);
    if (!ok)
      goto fail;
  }
  return m;
fail:
  movieClose(m);
  return NULL;
}
const uint32_t *movieNext(Movie *m, double *duration) {
  if (!m)
    return NULL;
  MP4D_track_t *t = m->mp4.track + m->track;
  if (m->sample >= t->sample_count)
    return NULL;
  unsigned bytes = 0, dts, pts, ticks = 0;
  int sync;
  int64_t off = MP4D_frame_offset(&m->mp4, m->track, m->sample++, &bytes, &dts,
                                  &pts, &ticks, &sync);
  if (bytes < 5 || bytes > 8388608)
    return NULL;
  if (bytes + 16 > m->capacity) {
    unsigned char *next = realloc(m->packet, bytes + 16);
    if (!next)
      return NULL;
    m->packet = next;
    m->capacity = bytes + 16;
  }
  if (readAt(off, m->packet, bytes, m->file))
    return NULL;
  memset(m->packet + bytes, 0, 16);
  unsigned char *p = m->packet;
  while (bytes >= 5) {
    unsigned n = ((unsigned)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
    if (!n || n > bytes - 4 || !decode(m, p + 4, n))
      return NULL;
    p += 4 + n;
    bytes -= 4 + n;
  }
  if (bytes || h264bsdPicWidth(&m->decoder) != 50 ||
      h264bsdPicHeight(&m->decoder) != 29)
    return NULL;
  unsigned id, key, errors;
  *duration = ticks ? (double)ticks / t->timescale : 1. / 24;
  return h264bsdNextOutputPictureBGRA(&m->decoder, &id, &key, &errors);
}
