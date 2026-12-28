// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef TB371FC_EARLY_LOG_TEXT_H
#define TB371FC_EARLY_LOG_TEXT_H
#include <Tb371fcEarlyLog.h>

typedef int (*TB371FC_EL_TEXT_WRITE)(void *, const char *, TB371FC_EL_U32);
typedef struct {
  TB371FC_EL_TEXT_WRITE write;
  void *context;
} TB371FC_EL_TEXT_CONTEXT;

// All strings here are fixed or validated header fields. Maximum line <512 B.
static inline void Tb371fcElTextString(char *line, TB371FC_EL_U32 *n, const char *s)
{ while (*s) line[(*n)++] = *s++; }
static inline void Tb371fcElTextNumber(char *line, TB371FC_EL_U32 *n, TB371FC_EL_U64 v)
{
  char digits[20]; TB371FC_EL_U32 count = 0;
  do { digits[count++] = (char)('0' + v % 10); v /= 10; } while (v);
  while (count) line[(*n)++] = digits[--count];
}
static inline int Tb371fcElTextRecord(void *context, TB371FC_EL_U64 sequence,
  const TB371FC_EL_U8 *payload, TB371FC_EL_U32 length)
{
  const char hex[] = "0123456789abcdef";
  TB371FC_EL_TEXT_CONTEXT *out = (TB371FC_EL_TEXT_CONTEXT *)context;
  char line[512]; TB371FC_EL_U32 n = 0, i;
  Tb371fcElTextString(line, &n, "JXLG TEXT seq=");
  Tb371fcElTextNumber(line, &n, sequence);
  Tb371fcElTextString(line, &n, " bytes=");
  Tb371fcElTextNumber(line, &n, length);
  Tb371fcElTextString(line, &n, " data=\"");
  for (i = 0; i < length; ++i) {
    TB371FC_EL_U8 c = payload[i];
    if (c >= 0x20 && c <= 0x7e && c != '\\' && c != '"') line[n++] = (char)c;
    else {
      line[n++] = '\\'; line[n++] = 'x';
      line[n++] = hex[c >> 4]; line[n++] = hex[c & 15];
    }
  }
  line[n++] = '"'; line[n++] = '\n';
  return out->write(out->context, line, n);
}

static inline int Tb371fcEarlyLogExportText(const volatile TB371FC_EL_U8 *snapshot,
  TB371FC_EL_U64 size, TB371FC_EL_TEXT_WRITE write, void *context)
{
  TB371FC_EL_REPORT report;
  TB371FC_EL_TEXT_CONTEXT output;
  char line[512]; TB371FC_EL_U32 n;
  int result;
  if (!write) return TB371FC_EL_BAD_ARGUMENT;
  // Validate and count before emitting BEGIN; no raw arbitrary memory is output.
  result = Tb371fcEarlyLogSnapshot(snapshot, size, 0, 0, &report);
  if (result != TB371FC_EL_OK) return result;
  n = 0;
  Tb371fcElTextString(line, &n, "JXLG BEGIN v=1 source=");
  Tb371fcElTextNumber(line, &n, report.header.source);
  Tb371fcElTextString(line, &n, " boot_seq=");
  Tb371fcElTextNumber(line, &n, report.header.boot_sequence);
  Tb371fcElTextString(line, &n, " boot_id=");
  Tb371fcElTextNumber(line, &n, report.header.boot_id);
  Tb371fcElTextString(line, &n, " build=");
  Tb371fcElTextString(line, &n, report.header.build_tag);
  Tb371fcElTextString(line, &n, " snapshot_crc=");
  Tb371fcElTextNumber(line, &n, Tb371fcEarlyLogCrc32(snapshot, TB371FC_EL_TOTAL_BYTES));
  line[n++] = '\n';
  if (write(context, line, n)) return TB371FC_EL_CALLBACK_STOP;
  n = 0;
  Tb371fcElTextString(line, &n, "JXLG RANGE first=");
  Tb371fcElTextNumber(line, &n, report.first_sequence);
  Tb371fcElTextString(line, &n, " highest=");
  Tb371fcElTextNumber(line, &n, report.highest_sequence);
  Tb371fcElTextString(line, &n, " gaps=");
  Tb371fcElTextNumber(line, &n, report.gaps);
  Tb371fcElTextString(line, &n, " corrupt=");
  Tb371fcElTextNumber(line, &n, report.invalid_records);
  Tb371fcElTextString(line, &n, " empty=");
  Tb371fcElTextNumber(line, &n, report.empty_records);
  line[n++] = '\n';
  if (write(context, line, n)) return TB371FC_EL_CALLBACK_STOP;
  output.write = write; output.context = context;
  result = Tb371fcEarlyLogSnapshot(snapshot, size, Tb371fcElTextRecord, &output, &report);
  if (result != TB371FC_EL_OK) return result;
  n = 0;
  Tb371fcElTextString(line, &n, "JXLG END records=");
  Tb371fcElTextNumber(line, &n, report.exported_records);
  Tb371fcElTextString(line, &n, " bytes=");
  Tb371fcElTextNumber(line, &n, report.exported_bytes);
  line[n++] = '\n';
  return write(context, line, n) ? TB371FC_EL_CALLBACK_STOP : TB371FC_EL_OK;
}
#endif
