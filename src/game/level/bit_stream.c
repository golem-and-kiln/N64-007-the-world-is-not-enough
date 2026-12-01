/* Modular unit level/bit_stream: BitStream_WriteBits, BitStream_ReadBits, BitStream_InitWriter and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void BitStream_WriteBits(void *stream_ptr, u32 value, s32 unused_flag, u32 bit_count) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;
    u32 i;
    s8 dst_mask;
    s8 src_mask;

    (void)unused_flag;
    gBitStream_WriteBits_Counter = 0U;
    for (i = 0U; i < bit_count; i = gBitStream_WriteBits_Counter) {
        dst_mask = (s8)(1 << stream->bit_offset);
        src_mask = (s8)(1U << gBitStream_WriteBits_Counter);
        gBitStream_WriteBits_State = src_mask;
        gBitStream_ReadBits_Buffer[0] = dst_mask;
        if ((value & (u32)(u8)src_mask) != 0U) {
            stream->byte_ptr[0] |= (u8)dst_mask;
        }
        if ((stream->bit_offset & 7) == 7) {
            stream->byte_ptr++;
            stream->byte_ptr[0] = 0U;
            stream->bit_offset = 0;
        } else {
            stream->bit_offset++;
        }
        gBitStream_WriteBits_Counter++;
    }
}

s32 BitStream_ReadBits(void *stream_ptr, s32 unused_flag, u32 bit_count) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;
    u32 i;
    s32 result = 0;
    s8 src_mask;
    s8 dst_mask;

    (void)unused_flag;
    gBitStream_WriteBits_Counter = 0U;
    for (i = 0U; i < bit_count; i = gBitStream_WriteBits_Counter) {
        src_mask = (s8)(1 << stream->bit_offset);
        dst_mask = (s8)(1U << gBitStream_WriteBits_Counter);
        gBitStream_ReadBits_Buffer[0] = src_mask;
        gBitStream_ReadBits_State = dst_mask;
        if ((stream->byte_ptr[0] & (u8)src_mask) != 0U) {
            result |= (s32)(u8)dst_mask;
        }
        if ((stream->bit_offset & 7) == 7) {
            stream->byte_ptr++;
            stream->bit_offset = 0;
        } else {
            stream->bit_offset++;
        }
        gBitStream_WriteBits_Counter++;
    }
    return result;
}

void BitStream_InitWriter(void *stream_ptr, s8 *buffer, s8 mode, s32 byte_capacity) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;

    if (stream != NULL) {
        stream->bit_capacity = byte_capacity * 8;
        BitStream_SetWriterBuffer(stream, buffer);
        stream->bit_offset = 0;
        stream->total_bits_processed = 0;
        stream->mode = mode;
    }
}

void BitStream_InitReader(void *stream_ptr, s32 buffer_addr, s8 mode, s32 byte_capacity) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;

    if (stream != NULL) {
        stream->bit_capacity = byte_capacity * 8;
        BitStream_SetReaderBuffer(stream, buffer_addr);
        stream->bit_offset = 0;
        stream->total_bits_processed = 0;
        stream->mode = mode;
    }
}

s32 BitStream_PutBits(void *stream_ptr, u32 value, s32 unused_flag, u32 bit_count) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;

    if (stream == NULL) {
        return 0;
    }
    BitStream_WriteBits(stream, value, unused_flag, bit_count);
    stream->total_bits_processed += (s32)bit_count;
    return stream->total_bits_processed;
}

s32 BitStream_GetBits(void *stream_ptr, s32 unused_flag, u32 bit_count) {
    BitStreamContext *stream = (BitStreamContext *)stream_ptr;

    if (stream == NULL) {
        return 0;
    }
    stream->total_bits_processed += (s32)bit_count;
    return BitStream_ReadBits(stream, unused_flag, bit_count);
}
