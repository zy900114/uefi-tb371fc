// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef TB371FC_EARLY_LOG_H
#define TB371FC_EARLY_LOG_H

/* Board-private retained RAM protocol. No allocation, libc, locks or MMIO.
 * Callers provide one serialized CPU and a frozen reader snapshot. All integer
 * encoding is little endian, independent of the compiler's host byte order.
 */
typedef unsigned char TB371FC_EL_U8;
typedef unsigned short TB371FC_EL_U16;
typedef unsigned int TB371FC_EL_U32;
typedef unsigned long long TB371FC_EL_U64;
typedef char TB371FC_EL_WIDTH_CHECK[(sizeof(TB371FC_EL_U8) == 1 &&
    sizeof(TB371FC_EL_U16) == 2 && sizeof(TB371FC_EL_U32) == 4 &&
    sizeof(TB371FC_EL_U64) == 8) ? 1 : -1];

#define TB371FC_EL_BASE 0xB0000000ULL
#define TB371FC_EL_REGION_BYTES 0x80000U
#define TB371FC_EL_HEADER_BYTES 128U
#define TB371FC_EL_RECORD_BYTES 128U
#define TB371FC_EL_RECORD_COUNT 240U
#define TB371FC_EL_PAYLOAD_BYTES 104U
#define TB371FC_EL_TOTAL_BYTES 30848U
#define TB371FC_EL_OWNER_OFFSET 0x7FFF4U
#define TB371FC_EL_MAGIC 0x474C584AU
#define TB371FC_EL_VERSION 1U
#define TB371FC_EL_COMMIT 0x58434D54U
#define TB371FC_EL_JLOG_MAGIC 0x474F4C4AU
#define TB371FC_EL_JLOG_CAPACITY (TB371FC_EL_REGION_BYTES - 32U)
#define TB371FC_EL_JOWN_MAGIC 0x4E574F4AU
#define TB371FC_EL_SOURCE_PROBE 1U
#define TB371FC_EL_SOURCE_XNU 2U
#define TB371FC_EL_MAX_U64 (~(TB371FC_EL_U64)0)
/* A bounded single append, not the lifetime stream capacity. */
#define TB371FC_EL_MAX_APPEND 0xFFFFFFFFULL
typedef char TB371FC_EL_GEOMETRY_CHECK[(TB371FC_EL_TOTAL_BYTES ==
    TB371FC_EL_HEADER_BYTES + TB371FC_EL_RECORD_COUNT * TB371FC_EL_RECORD_BYTES &&
    TB371FC_EL_TOTAL_BYTES < TB371FC_EL_OWNER_OFFSET) ? 1 : -1];

#ifndef TB371FC_EL_BARRIER
# if defined(__aarch64__) || defined(__arm64__)
#  define TB371FC_EL_BARRIER() __asm__ volatile("dsb sy" ::: "memory")
# elif defined(__GNUC__) || defined(__clang__)
#  define TB371FC_EL_BARRIER() __atomic_thread_fence(__ATOMIC_SEQ_CST)
# else
#  error "Define TB371FC_EL_BARRIER() for this platform"
# endif
#endif

/* Tests may interrupt after any byte store. Production has no hook. */
#ifndef TB371FC_EL_WRITE_HOOK
# define TB371FC_EL_WRITE_HOOK(offset, value) ((void)0)
#endif

enum {
    TB371FC_EL_OK = 0,
    TB371FC_EL_BAD_ARGUMENT = -1,
    TB371FC_EL_BAD_HEADER = -2,
    TB371FC_EL_BAD_JLOG = -3,
    TB371FC_EL_INACTIVE = -4,
    TB371FC_EL_OVERFLOW = -5,
    TB371FC_EL_CALLBACK_STOP = -6
};

typedef struct {
    TB371FC_EL_U32 boot_sequence;
    TB371FC_EL_U32 source;
    TB371FC_EL_U64 boot_id;
    char build_tag[32];
} TB371FC_EL_HEADER;

typedef struct {
    volatile TB371FC_EL_U8 *memory;
    TB371FC_EL_U64 boot_id;
    TB371FC_EL_U64 sequence;
    TB371FC_EL_U32 boot_sequence;
    TB371FC_EL_U32 source;
    TB371FC_EL_U32 tail_length;
    TB371FC_EL_U32 active;
    TB371FC_EL_U8 tail[TB371FC_EL_PAYLOAD_BYTES];
} TB371FC_EL_STATE;

typedef struct {
    TB371FC_EL_HEADER header;
    TB371FC_EL_U64 first_sequence;
    TB371FC_EL_U64 highest_sequence;
    TB371FC_EL_U64 exported_bytes;
    TB371FC_EL_U32 valid_records;
    TB371FC_EL_U32 invalid_records;
    TB371FC_EL_U32 empty_records;
    TB371FC_EL_U32 exported_records;
    TB371FC_EL_U32 gaps;
} TB371FC_EL_REPORT;

typedef int (*TB371FC_EL_EXPORT)(void *context, TB371FC_EL_U64 sequence,
    const TB371FC_EL_U8 *payload, TB371FC_EL_U32 length);

static inline TB371FC_EL_U16
Tb371fcEarlyLogGet16(const volatile TB371FC_EL_U8 *p)
{
    return (TB371FC_EL_U16)((TB371FC_EL_U16)p[0] | ((TB371FC_EL_U16)p[1] << 8));
}

static inline TB371FC_EL_U32
Tb371fcEarlyLogGet32(const volatile TB371FC_EL_U8 *p)
{
    return (TB371FC_EL_U32)p[0] | ((TB371FC_EL_U32)p[1] << 8) |
        ((TB371FC_EL_U32)p[2] << 16) | ((TB371FC_EL_U32)p[3] << 24);
}

static inline TB371FC_EL_U64
Tb371fcEarlyLogGet64(const volatile TB371FC_EL_U8 *p)
{
    return (TB371FC_EL_U64)Tb371fcEarlyLogGet32(p) |
        ((TB371FC_EL_U64)Tb371fcEarlyLogGet32(p + 4) << 32);
}

static inline void
Tb371fcEarlyLogPut32(TB371FC_EL_U8 *p, TB371FC_EL_U32 v)
{
    TB371FC_EL_U32 i;
    for (i = 0; i != 4; ++i) p[i] = (TB371FC_EL_U8)(v >> (i * 8));
}

static inline void
Tb371fcEarlyLogPut64(TB371FC_EL_U8 *p, TB371FC_EL_U64 v)
{
    Tb371fcEarlyLogPut32(p, (TB371FC_EL_U32)v);
    Tb371fcEarlyLogPut32(p + 4, (TB371FC_EL_U32)(v >> 32));
}

static inline TB371FC_EL_U32
Tb371fcEarlyLogCrc32(const volatile TB371FC_EL_U8 *p, TB371FC_EL_U32 n)
{
    TB371FC_EL_U32 crc = 0xFFFFFFFFU, i, bit;
    for (i = 0; i != n; ++i) {
        crc ^= p[i];
        for (bit = 0; bit != 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
    }
    return crc ^ 0xFFFFFFFFU;
}

static inline void
Tb371fcEarlyLogStore(volatile TB371FC_EL_U8 *memory, TB371FC_EL_U32 offset,
    TB371FC_EL_U8 value)
{
    memory[offset] = value;
    TB371FC_EL_WRITE_HOOK(offset, value);
}

static inline void
Tb371fcEarlyLogStore32(volatile TB371FC_EL_U8 *memory, TB371FC_EL_U32 offset,
    TB371FC_EL_U32 value)
{
    TB371FC_EL_U32 i;
    for (i = 0; i != 4; ++i)
        Tb371fcEarlyLogStore(memory, offset + i, (TB371FC_EL_U8)(value >> (8 * i)));
}

static inline int
Tb371fcEarlyLogTagValid(const volatile TB371FC_EL_U8 *tag)
{
    TB371FC_EL_U32 i;
    int ended = 0;
    if (tag[0] == 0) return 0;
    for (i = 0; i != 32; ++i) {
        TB371FC_EL_U8 c = tag[i];
        if (c == 0) ended = 1;
        else if (ended || c < 0x20 || c > 0x7E) return 0;
    }
    return ended;
}

static inline int
Tb371fcEarlyLogHeaderValidate(const volatile TB371FC_EL_U8 *memory,
    TB371FC_EL_U64 bytes, TB371FC_EL_HEADER *out_header)
{
    TB371FC_EL_U32 i, source;
    if (!memory || bytes < TB371FC_EL_HEADER_BYTES) return TB371FC_EL_BAD_ARGUMENT;
    source = Tb371fcEarlyLogGet32(memory + 24);
    if (Tb371fcEarlyLogGet32(memory) != TB371FC_EL_MAGIC ||
        Tb371fcEarlyLogGet16(memory + 4) != TB371FC_EL_VERSION ||
        Tb371fcEarlyLogGet16(memory + 6) != TB371FC_EL_HEADER_BYTES ||
        Tb371fcEarlyLogGet32(memory + 8) != TB371FC_EL_RECORD_BYTES ||
        Tb371fcEarlyLogGet32(memory + 12) != TB371FC_EL_RECORD_COUNT ||
        Tb371fcEarlyLogGet32(memory + 16) != TB371FC_EL_TOTAL_BYTES ||
        Tb371fcEarlyLogGet32(memory + 20) == 0 ||
        (source != TB371FC_EL_SOURCE_PROBE && source != TB371FC_EL_SOURCE_XNU) ||
        Tb371fcEarlyLogGet32(memory + 28) != 0 ||
        Tb371fcEarlyLogGet64(memory + 32) == 0 ||
        Tb371fcEarlyLogGet64(memory + 40) != TB371FC_EL_BASE ||
        Tb371fcEarlyLogGet32(memory + 48) != TB371FC_EL_REGION_BYTES ||
        Tb371fcEarlyLogGet32(memory + 52) != 0 ||
        !Tb371fcEarlyLogTagValid(memory + 56)) return TB371FC_EL_BAD_HEADER;
    for (i = 88; i != 124; ++i)
        if (memory[i] != 0) return TB371FC_EL_BAD_HEADER;
    if (Tb371fcEarlyLogGet32(memory + 124) != Tb371fcEarlyLogCrc32(memory, 124))
        return TB371FC_EL_BAD_HEADER;
    if (out_header) {
        out_header->boot_sequence = Tb371fcEarlyLogGet32(memory + 20);
        out_header->source = source;
        out_header->boot_id = Tb371fcEarlyLogGet64(memory + 32);
        for (i = 0; i != 32; ++i) out_header->build_tag[i] = (char)memory[56 + i];
    }
    return TB371FC_EL_OK;
}

static inline int
Tb371fcEarlyLogBegin(TB371FC_EL_STATE *state, volatile TB371FC_EL_U8 *memory,
    TB371FC_EL_U64 bytes, TB371FC_EL_U32 source, TB371FC_EL_U64 boot_id,
    const char *build_tag)
{
    TB371FC_EL_U8 header[TB371FC_EL_HEADER_BYTES];
    TB371FC_EL_U32 i, tag_length = 0, boot_sequence;
    if (state) state->active = 0;
    if (!state || !memory || bytes < TB371FC_EL_REGION_BYTES || !build_tag || !boot_id ||
        (source != TB371FC_EL_SOURCE_PROBE && source != TB371FC_EL_SOURCE_XNU))
        return TB371FC_EL_BAD_ARGUMENT;
    while (tag_length < 32 && build_tag[tag_length]) {
        TB371FC_EL_U8 c = (TB371FC_EL_U8)build_tag[tag_length];
        if (c < 0x20 || c > 0x7E) return TB371FC_EL_BAD_ARGUMENT;
        ++tag_length;
    }
    if (!tag_length || tag_length == 32) return TB371FC_EL_BAD_ARGUMENT;
    boot_sequence = Tb371fcEarlyLogGet32(memory + 12);
    if (Tb371fcEarlyLogGet32(memory) != TB371FC_EL_JLOG_MAGIC ||
        Tb371fcEarlyLogGet32(memory + 8) != TB371FC_EL_JLOG_CAPACITY ||
        Tb371fcEarlyLogGet32(memory + 4) > TB371FC_EL_JLOG_CAPACITY || !boot_sequence ||
        Tb371fcEarlyLogGet32(memory + TB371FC_EL_OWNER_OFFSET) != TB371FC_EL_JOWN_MAGIC ||
        Tb371fcEarlyLogGet32(memory + TB371FC_EL_OWNER_OFFSET + 4) != boot_sequence)
        return TB371FC_EL_BAD_JLOG;
    for (i = 0; i != TB371FC_EL_HEADER_BYTES; ++i) header[i] = 0;
    Tb371fcEarlyLogPut32(header, TB371FC_EL_MAGIC);
    header[4] = TB371FC_EL_VERSION;
    header[6] = TB371FC_EL_HEADER_BYTES;
    Tb371fcEarlyLogPut32(header + 8, TB371FC_EL_RECORD_BYTES);
    Tb371fcEarlyLogPut32(header + 12, TB371FC_EL_RECORD_COUNT);
    Tb371fcEarlyLogPut32(header + 16, TB371FC_EL_TOTAL_BYTES);
    Tb371fcEarlyLogPut32(header + 20, boot_sequence);
    Tb371fcEarlyLogPut32(header + 24, source);
    Tb371fcEarlyLogPut64(header + 32, boot_id);
    Tb371fcEarlyLogPut64(header + 40, TB371FC_EL_BASE);
    Tb371fcEarlyLogPut32(header + 48, TB371FC_EL_REGION_BYTES);
    for (i = 0; i != tag_length; ++i) header[56 + i] = (TB371FC_EL_U8)build_tag[i];
    Tb371fcEarlyLogPut32(header + 124, Tb371fcEarlyLogCrc32(header, 124));

    /* Invalidate the epoch before removing any old record's commit. */
    Tb371fcEarlyLogStore32(memory, 0, 0);
    TB371FC_EL_BARRIER();
    for (i = 0; i != TB371FC_EL_RECORD_COUNT; ++i)
        Tb371fcEarlyLogStore32(memory, TB371FC_EL_HEADER_BYTES + i * TB371FC_EL_RECORD_BYTES + 124, 0);
    for (i = 4; i != TB371FC_EL_HEADER_BYTES; ++i)
        Tb371fcEarlyLogStore(memory, i, header[i]);
    TB371FC_EL_BARRIER();
    Tb371fcEarlyLogStore32(memory, 0, TB371FC_EL_MAGIC);
    TB371FC_EL_BARRIER();
    state->memory = memory;
    state->boot_id = boot_id;
    state->sequence = 1;
    state->boot_sequence = boot_sequence;
    state->source = source;
    state->tail_length = 0;
    for (i = 0; i != TB371FC_EL_PAYLOAD_BYTES; ++i) state->tail[i] = 0;
    state->active = 1;
    return TB371FC_EL_OK;
}

static inline TB371FC_EL_U32
Tb371fcEarlyLogRecordCommit(TB371FC_EL_U64 sequence)
{
    return TB371FC_EL_COMMIT ^ (TB371FC_EL_U32)sequence ^ (TB371FC_EL_U32)(sequence >> 32);
}

static inline void
Tb371fcEarlyLogPublish(TB371FC_EL_STATE *state)
{
    TB371FC_EL_U8 record[TB371FC_EL_RECORD_BYTES];
    TB371FC_EL_U32 i, offset = TB371FC_EL_HEADER_BYTES +
        (TB371FC_EL_U32)((state->sequence - 1) % TB371FC_EL_RECORD_COUNT) * TB371FC_EL_RECORD_BYTES;
    for (i = 0; i != TB371FC_EL_RECORD_BYTES; ++i) record[i] = 0;
    Tb371fcEarlyLogPut64(record, state->sequence);
    Tb371fcEarlyLogPut32(record + 8, state->tail_length);
    for (i = 0; i != state->tail_length; ++i) record[16 + i] = state->tail[i];
    Tb371fcEarlyLogPut32(record + 120, Tb371fcEarlyLogCrc32(record, 120));
    Tb371fcEarlyLogStore32(state->memory, offset + 124, 0);
    TB371FC_EL_BARRIER();
    for (i = 0; i != 124; ++i) Tb371fcEarlyLogStore(state->memory, offset + i, record[i]);
    TB371FC_EL_BARRIER();
    Tb371fcEarlyLogStore32(state->memory, offset + 124, Tb371fcEarlyLogRecordCommit(state->sequence));
    TB371FC_EL_BARRIER();
}

static inline int
Tb371fcEarlyLogAppend(TB371FC_EL_STATE *state, const void *data, TB371FC_EL_U64 bytes)
{
    const TB371FC_EL_U8 *input = (const TB371FC_EL_U8 *)data;
    TB371FC_EL_U64 remaining = bytes, additional = 0;
    TB371FC_EL_U32 available, n, i;
    if (!state) return TB371FC_EL_BAD_ARGUMENT;
    if (!state->active || !state->memory || !state->sequence ||
        state->tail_length > TB371FC_EL_PAYLOAD_BYTES) return TB371FC_EL_INACTIVE;
    if (Tb371fcEarlyLogGet32(state->memory) != TB371FC_EL_MAGIC ||
        Tb371fcEarlyLogGet64(state->memory + 32) != state->boot_id ||
        Tb371fcEarlyLogGet32(state->memory + 20) != state->boot_sequence ||
        Tb371fcEarlyLogGet32(state->memory + 24) != state->source) return TB371FC_EL_INACTIVE;
    if (!bytes) return TB371FC_EL_OK;
    if (!input) return TB371FC_EL_BAD_ARGUMENT;
    if (bytes > TB371FC_EL_MAX_APPEND) return TB371FC_EL_OVERFLOW;
    available = TB371FC_EL_PAYLOAD_BYTES - state->tail_length;
    if (bytes > available) {
        TB371FC_EL_U64 beyond = bytes - available;
        additional = beyond / TB371FC_EL_PAYLOAD_BYTES + (beyond % TB371FC_EL_PAYLOAD_BYTES != 0);
    }
    if (additional > TB371FC_EL_MAX_U64 - state->sequence) return TB371FC_EL_OVERFLOW;
    /* Zero is reserved for an uncommitted slot. The specified XOR commit has
     * one unrepresentable sequence per high 32-bit word. MAX_APPEND bounds
     * this search to at most two words, without touching caller data or RAM.
     */
    {
        TB371FC_EL_U64 last = state->sequence + additional;
        TB371FC_EL_U64 high = state->sequence >> 32;
        TB371FC_EL_U64 last_high = last >> 32;
        for (;;) {
            TB371FC_EL_U64 zero_commit_sequence = (high << 32) |
                (TB371FC_EL_U64)((TB371FC_EL_U32)high ^ TB371FC_EL_COMMIT);
            if (zero_commit_sequence >= state->sequence && zero_commit_sequence <= last)
                return TB371FC_EL_OVERFLOW;
            if (high == last_high) break;
            ++high;
        }
    }
    while (remaining) {
        if (state->tail_length == TB371FC_EL_PAYLOAD_BYTES) {
            ++state->sequence;
            state->tail_length = 0;
        }
        available = TB371FC_EL_PAYLOAD_BYTES - state->tail_length;
        n = remaining < available ? (TB371FC_EL_U32)remaining : available;
        for (i = 0; i != n; ++i) state->tail[state->tail_length + i] = *input++;
        state->tail_length += n;
        remaining -= n;
        Tb371fcEarlyLogPublish(state);
    }
    return TB371FC_EL_OK;
}

/* Returns 1 for a valid record, 0 for an uncommitted slot, -1 for corruption. */
static inline int
Tb371fcEarlyLogRecordValidate(const volatile TB371FC_EL_U8 *record,
    TB371FC_EL_U32 slot, TB371FC_EL_U64 *out_sequence, TB371FC_EL_U32 *out_length)
{
    TB371FC_EL_U64 sequence;
    TB371FC_EL_U32 length, commit, i;
    if (!record || slot >= TB371FC_EL_RECORD_COUNT) return -1;
    commit = Tb371fcEarlyLogGet32(record + 124);
    if (!commit) return 0;
    sequence = Tb371fcEarlyLogGet64(record);
    length = Tb371fcEarlyLogGet32(record + 8);
    if (!sequence || slot >= TB371FC_EL_RECORD_COUNT ||
        (sequence - 1) % TB371FC_EL_RECORD_COUNT != slot ||
        length == 0 || length > TB371FC_EL_PAYLOAD_BYTES ||
        Tb371fcEarlyLogGet32(record + 12) != 0 ||
        commit != Tb371fcEarlyLogRecordCommit(sequence)) return -1;
    for (i = length; i != TB371FC_EL_PAYLOAD_BYTES; ++i)
        if (record[16 + i] != 0) return -1;
    if (Tb371fcEarlyLogGet32(record + 120) != Tb371fcEarlyLogCrc32(record, 120)) return -1;
    if (out_sequence) *out_sequence = sequence;
    if (out_length) *out_length = length;
    return 1;
}

static inline int
Tb371fcEarlyLogSnapshot(const volatile TB371FC_EL_U8 *memory, TB371FC_EL_U64 bytes,
    TB371FC_EL_EXPORT callback, void *context, TB371FC_EL_REPORT *out_report)
{
    TB371FC_EL_REPORT report = {0};
    TB371FC_EL_U8 record[TB371FC_EL_RECORD_BYTES];
    TB371FC_EL_U32 slot, i, n, length, offset;
    TB371FC_EL_U64 sequence, expected;
    int result;
    if (!memory || bytes < TB371FC_EL_TOTAL_BYTES) return TB371FC_EL_BAD_ARGUMENT;
    result = Tb371fcEarlyLogHeaderValidate(memory, bytes, &report.header);
    if (result != TB371FC_EL_OK) return result;
    for (slot = 0; slot != TB371FC_EL_RECORD_COUNT; ++slot) {
        offset = TB371FC_EL_HEADER_BYTES + slot * TB371FC_EL_RECORD_BYTES;
        for (i = 0; i != TB371FC_EL_RECORD_BYTES; ++i) record[i] = memory[offset + i];
        result = Tb371fcEarlyLogRecordValidate(record, slot, &sequence, &length);
        if (result == 0) ++report.empty_records;
        else if (result < 0) ++report.invalid_records;
        else {
            ++report.valid_records;
            if (sequence > report.highest_sequence) report.highest_sequence = sequence;
        }
    }
    if (report.highest_sequence) {
        report.first_sequence = report.highest_sequence >= TB371FC_EL_RECORD_COUNT ?
            report.highest_sequence - (TB371FC_EL_RECORD_COUNT - 1) : 1;
        n = (TB371FC_EL_U32)(report.highest_sequence - report.first_sequence + 1);
        /* Bounded by 240 even if a valid record has sequence UINT64_MAX. */
        for (i = 0; i != n; ++i) {
            TB371FC_EL_U32 byte;
            expected = report.first_sequence + i;
            slot = (TB371FC_EL_U32)((expected - 1) % TB371FC_EL_RECORD_COUNT);
            offset = TB371FC_EL_HEADER_BYTES + slot * TB371FC_EL_RECORD_BYTES;
            for (byte = 0; byte != TB371FC_EL_RECORD_BYTES; ++byte) record[byte] = memory[offset + byte];
            result = Tb371fcEarlyLogRecordValidate(record, slot, &sequence, &length);
            if (result != 1 || sequence != expected) { ++report.gaps; continue; }
            if (callback && callback(context, sequence, record + 16, length)) {
                if (out_report) *out_report = report;
                return TB371FC_EL_CALLBACK_STOP;
            }
            ++report.exported_records;
            report.exported_bytes += length;
        }
    }
    if (out_report) *out_report = report;
    return TB371FC_EL_OK;
}

#endif
