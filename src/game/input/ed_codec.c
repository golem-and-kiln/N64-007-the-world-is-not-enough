/* Modular unit input/ed_codec: Codec_CopyUncompressedEd, Codec_StubA, Codec_StubB and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

static inline void Input_EdConsumePeeked(InputEdBitReader *br, s32 bit_len);
static inline u32 Input_EdPeek15(const InputEdBitReader *br);
static inline u32 Input_EdReadBits(InputEdBitReader *br, s32 bit_count);

static inline u32 Input_EdReadBits(InputEdBitReader *br, s32 bit_count) {
    u32 mask = (1U << bit_count) - 1U;
    u32 val;

    br->bits_avail -= bit_count;
    if (br->bits_avail < 0) {
        u32 old_next = br->next_word;

        br->next_word = *br->word_ptr++;
        val = (br->bit_buf + (old_next << (br->bits_avail + bit_count))) & mask;
        br->bit_buf = old_next >> -br->bits_avail;
        br->bits_avail += 0x20;
    } else {
        val = br->bit_buf & mask;
        br->bit_buf >>= bit_count;
    }
    return val;
}

static inline u32 Input_EdPeek15(const InputEdBitReader *br) {
    if (br->bits_avail < 0xF) {
        return br->bit_buf + (br->next_word << br->bits_avail);
    }
    return br->bit_buf;
}

static inline void Input_EdConsumePeeked(InputEdBitReader *br, s32 bit_len) {
    br->bits_avail -= bit_len;
    br->bit_buf >>= bit_len;
    if (br->bits_avail < 0) {
        u32 old_next = br->next_word;

        br->next_word = *br->word_ptr++;
        br->bit_buf = old_next >> -br->bits_avail;
        br->bits_avail += 0x20;
    }
}

void Codec_CopyUncompressedEd(u32 *stream_ctx) {
    InputEdStreamContext *ctx = Input_U32PtrToEdCtx(stream_ctx);
    u8 *dst = ctx->dst;
    u32 count = ctx->compressed_size;
    u8 *src = (OpaquePtr)((BytePtr)(ctx->src) + (0xC));
    u32 i;

    if (src >= dst || (dst >= src + count)) {
        for (i = 0; i < count; i++) {
            dst[i] = src[i];
        }
    } else {
        for (i = count; i > 0U; i--) {
            dst[i - 1U] = src[i - 1U];
        }
    }
}

void Codec_StubA(void) {
}

void Codec_StubB(void) {
}

void Codec_DecompressEdMode1(u32 *stream_ctx) {
    InputEdStreamContext *ctx = Input_U32PtrToEdCtx(stream_ctx);
    u8 *dst = ctx->dst;
    InputEdHeader *hdr = ctx->src;
    InputEdBitReader br;
    u32 cur_len_nibble = 0;
    u16 *lit_table = Input_GetEdLitHuffTable();
    u16 *dist_table = Input_GetEdDistHuffTable();
    u32 *bit_counts = Input_GetEdBitCounts();
    u32 *code_lengths = Input_GetEdCodeLengths();
    u32 *symbols = Input_GetEdSymbols();
    u32 *codes = Input_GetEdCodes();
    u8 *max_sub_lens = Input_GetEdMaxSubLen();
    const u8 *len_extra = Input_GetEdLenExtraBits();
    const u8 *len_base = Input_GetEdLenBase();
    const s8 *dist_extra = Input_GetEdDistExtraBits();
    const u16 *dist_base = Input_GetEdDistBase();

    br.bit_buf = hdr->first_words[0];
    br.next_word = hdr->first_words[1];
    br.word_ptr = &hdr->first_words[2];
    br.bits_avail = 0x20;

    while (TRUE) {
        if (Input_EdReadBits(&br, 1) == 0U) {
            u32 lit_count = Input_EdReadBits(&br, 0xF);
            u32 k;

            for (k = 0; k < lit_count; k++) {
                *dst++ = (u8)Input_EdReadBits(&br, 8);
            }
            if (Input_EdReadBits(&br, 1) != 0U) {
                return;
            }
            continue;
        }

        {
            s32 pass;

            for (pass = 0; pass < 2; pass++) {
                u16 *active_table = (pass == 0) ? lit_table : dist_table;
                u32 root_bits = (pass == 0) ? 0xAU : 8U;
                u32 sym_count = Input_EdReadBits(&br, 9);

                if (sym_count != 0U) {
                    u32 bl_idx;
                    u32 sym_idx;
                    u32 bit_len;
                    u32 sorted_count = 0;
                    u32 total_syms = 0;
                    u32 code_val;
                    u32 code_len;
                    u32 next_code = 0;
                    u32 sub_mask_size = 1U << root_bits;
                    u32 sub_idx;
                    u32 first_tbl_end;

                    for (bl_idx = 1U; bl_idx < 0x21U; bl_idx++) {
                        bit_counts[bl_idx] = 0U;
                    }
                    for (sym_idx = 0; sym_idx < sym_count; sym_idx++) {
                        if (Input_EdReadBits(&br, 1) == 1U) {
                            cur_len_nibble = Input_EdReadBits(&br, 4);
                        }
                        code_lengths[sym_idx] = cur_len_nibble;
                        bit_counts[cur_len_nibble]++;
                    }
                    bit_counts[0] = 0U;
                    for (bit_len = 1U; bit_len < 0x10U; bit_len++) {
                        for (sym_idx = 0; sym_idx < sym_count; sym_idx++) {
                            if (code_lengths[sym_idx] == bit_len) {
                                symbols[sorted_count++] = sym_idx;
                            }
                        }
                    }
                    for (bit_len = 1U; bit_len < 0x10U; bit_len++) {
                        u32 cnt = bit_counts[bit_len];
                        u32 k;

                        for (k = 0; k < cnt; k++) {
                            code_lengths[total_syms++] = bit_len;
                        }
                    }
                    code_lengths[total_syms] = 0U;
                    code_len = code_lengths[0];
                    sym_idx = 0;
                    if (code_len != 0U) {
                        while (code_lengths[sym_idx] != 0U) {
                            if (code_lengths[sym_idx] == code_len) {
                                while (code_lengths[sym_idx] == code_len) {
                                    u32 raw_bits = next_code | (1U << code_len);
                                    u32 rev_code = 0U;

                                    next_code++;
                                    while (raw_bits != 1U) {
                                        rev_code = (rev_code * 2U) + (raw_bits & 1U);
                                        raw_bits >>= 1;
                                    }
                                    codes[sym_idx] = rev_code;
                                    sym_idx++;
                                }
                            }
                            next_code *= 2U;
                            code_len++;
                        }
                    }
                    for (sub_idx = 0; sub_idx < sub_mask_size; sub_idx++) {
                        max_sub_lens[sub_idx] = 0U;
                    }
                    code_len = 1U;
                    sym_idx = 0;
                    while (code_len < root_bits) {
                        u32 cnt = bit_counts[code_len];
                        u32 step = 1U << code_len;
                        u32 k;

                        for (k = 0; k < cnt; k++) {
                            u32 fill_pos = codes[sym_idx];

                            while ((fill_pos >> root_bits) == 0U) {
                                active_table[fill_pos] = (u16)((symbols[sym_idx] << 7) + code_len);
                                fill_pos += step;
                            }
                            sym_idx++;
                        }
                        code_len++;
                    }
                    first_tbl_end = sym_idx;
                    while (code_len < 0x10U) {
                        u32 cnt = bit_counts[code_len];
                        u32 k;

                        for (k = 0; k < cnt; k++) {
                            u32 len_val = code_lengths[sym_idx];
                            u32 prefix = codes[sym_idx] & (sub_mask_size - 1U);

                            if ((u32)max_sub_lens[prefix] < len_val) {
                                max_sub_lens[prefix] = (u8)len_val;
                            }
                            sym_idx++;
                        }
                        code_len++;
                    }
                    code_val = 0U;
                    for (sub_idx = 0; sub_idx < sub_mask_size; sub_idx++) {
                        u8 sub_len = max_sub_lens[sub_idx];

                        if (sub_len != 0U) {
                            u32 diff = (u32)sub_len - root_bits;

                            if (diff >= 8U) {
                                ctx->status = -8;
                                return;
                            }
                            active_table[sub_idx] = (u16)((code_val << 7) + (diff * 0x10U));
                            code_val += 1U << diff;
                        }
                    }
                    if (code_val >= 0x200U) {
                        ctx->status = -9;
                        return;
                    }
                    sym_idx = first_tbl_end;
                    code_len = root_bits;
                    while (code_len < 0x10U) {
                        u32 cnt = bit_counts[code_len];
                        u32 k;

                        for (k = 0; k < cnt; k++) {
                            u32 full_code = codes[sym_idx];
                            u16 root_entry = active_table[full_code & (sub_mask_size - 1U)];
                            u32 sub_off = full_code >> root_bits;
                            u32 sub_step = 1U << (code_lengths[sym_idx] - root_bits);
                            u32 sub_bits = (root_entry >> 4) & 7U;
                            u16 *sub_tbl = &active_table[(root_entry >> 7) + sub_mask_size];

                            while ((sub_off >> sub_bits) == 0U) {
                                sub_tbl[sub_off] = (u16)((symbols[sym_idx] << 7) + code_lengths[sym_idx]);
                                sub_off += sub_step;
                            }
                            sym_idx++;
                        }
                        code_len++;
                    }
                }
            }
        }

        while (TRUE) {
            u32 peek = Input_EdPeek15(&br);
            u16 lit_entry = lit_table[peek & 0x3FFU];
            u32 lit_bits = lit_entry & 0xFU;
            u32 sym;

            if (lit_bits == 0U) {
                lit_entry = lit_table[0x400U + ((peek >> 0xA) & ((1U << ((lit_entry >> 4) & 7U)) - 1U)) + (lit_entry >> 7)];
                lit_bits = lit_entry & 0xFU;
            }
            Input_EdConsumePeeked(&br, (s32)lit_bits);
            sym = lit_entry >> 7;
            if (sym < 0x100U) {
                *dst++ = (u8)sym;
                continue;
            }
            if (sym == 0x100U) {
                if (Input_EdReadBits(&br, 1) != 0U) {
                    return;
                }
                break;
            }

            {
                u8 extra_len_bits = len_extra[sym];
                u32 extra_len = (extra_len_bits != 0U) ? Input_EdReadBits(&br, extra_len_bits) : 0U;
                u32 match_len = (u32)len_base[sym] + extra_len + 3U;
                u32 dist_peek = Input_EdPeek15(&br);
                u16 dist_entry = dist_table[dist_peek & 0xFFU];
                u32 dist_bits = dist_entry & 0xFU;
                u32 dist_sym;
                s8 extra_dist_bits;
                u32 extra_dist;
                u32 dist_offset;
                u8 *copy_src;

                if (dist_bits == 0U) {
                    dist_entry = dist_table[0x100U + ((dist_peek >> 8) & ((1U << ((dist_entry >> 4) & 7U)) - 1U)) + (dist_entry >> 7)];
                    dist_bits = dist_entry & 0xFU;
                }
                Input_EdConsumePeeked(&br, (s32)dist_bits);
                dist_sym = dist_entry >> 7;
                extra_dist_bits = dist_extra[dist_sym];
                extra_dist = (extra_dist_bits != 0) ? Input_EdReadBits(&br, extra_dist_bits) : 0U;
                dist_offset = (u32)dist_base[dist_sym] + extra_dist;
                copy_src = dst - (s32)dist_offset - 1;
                if (dist_offset == 0U) {
                    u8 repeat_byte = *copy_src;
                    while (match_len != 0U) {
                        *dst++ = repeat_byte;
                        match_len--;
                    }
                } else {
                    while (match_len != 0U) {
                        *dst++ = *copy_src++;
                        match_len--;
                    }
                }
            }
        }
    }
}

void Codec_DecompressEdMode2(u32 *stream_ctx) {
    InputEdStreamContext *ctx = Input_U32PtrToEdCtx(stream_ctx);
    u8 *dst = ctx->dst;
    InputEdHeader *hdr = ctx->src;
    InputEdBitReader br;

    br.bit_buf = hdr->first_words[0];
    br.next_word = hdr->first_words[1];
    br.word_ptr = &hdr->first_words[2];
    br.bits_avail = 0x20;

    while (TRUE) {
        u32 match_len;
        u32 dist_hi = 0U;
        u32 dist_lo;
        u8 *copy_src;

        if (Input_EdReadBits(&br, 1) == 0U) {
            *dst++ = (u8)Input_EdReadBits(&br, 8);
            continue;
        }
        if (Input_EdReadBits(&br, 1) == 0U) {
            match_len = Input_EdReadBits(&br, 1) + 4U;
            if (Input_EdReadBits(&br, 1) != 0U) {
                match_len = ((match_len - 1U) * 2U) + Input_EdReadBits(&br, 1);
            }
            if (match_len == 9U) {
                u32 lit_run = (Input_EdReadBits(&br, 4) * 4U) + 0xBU;
                u32 k;

                for (k = 0; k < lit_run; k++) {
                    *dst++ = (u8)Input_EdReadBits(&br, 8);
                }
                continue;
            }
        } else if (Input_EdReadBits(&br, 1) == 0U) {
            u32 short_dist = Input_EdReadBits(&br, 8) + 1U;

            copy_src = dst - (s32)short_dist;
            *dst++ = *copy_src++;
            *dst++ = *copy_src++;
            continue;
        } else if (Input_EdReadBits(&br, 1) == 0U) {
            match_len = 3U;
        } else {
            u32 len_ext = Input_EdReadBits(&br, 8);

            if (len_ext == 0U) {
                return;
            }
            match_len = len_ext + 8U;
        }

        if (Input_EdReadBits(&br, 1) != 0U) {
            dist_hi = Input_EdReadBits(&br, 1);
            if (Input_EdReadBits(&br, 1) != 0U) {
                dist_hi = (dist_hi * 2U) + Input_EdReadBits(&br, 1) + 4U;
                if (Input_EdReadBits(&br, 1) == 0U) {
                    dist_hi = (dist_hi * 2U) + Input_EdReadBits(&br, 1);
                }
            } else if (dist_hi == 0U) {
                dist_hi = Input_EdReadBits(&br, 1) + 2U;
            }
        }
        dist_lo = Input_EdReadBits(&br, 8);
        copy_src = dst - (s32)((dist_hi << 8) + dist_lo + 1U);
        while (match_len != 0U) {
            *dst++ = *copy_src++;
            match_len--;
        }
    }
}

void Codec_DecompressEdStream(u32 *stream_ctx) {
    InputEdStreamContext *ctx = Input_U32PtrToEdCtx(stream_ctx);

    Codec_ParseEdHeader(ctx);
    if (ctx->status == 0) {
        switch ((InputEdMode)ctx->mode) {
        case INPUT_ED_MODE_UNCOMPRESSED:
            Codec_CopyUncompressedEd(stream_ctx);
            break;
        case INPUT_ED_MODE_HUFFMAN_LZ:
            Codec_DecompressEdMode1(stream_ctx);
            break;
        case INPUT_ED_MODE_LZ_FAST:
            Codec_DecompressEdMode2(stream_ctx);
            break;
        default:
            break;
        }
    }
}

void Codec_ParseEdHeader(void *stream_ctx) {
    InputEdStreamContext *ctx = stream_ctx;
    InputEdHeader *hdr = ctx->src;
    s32 status = -3;

    if (hdr->magic[0] == 'E' && hdr->magic[1] == 'D' && hdr->magic[2] == 'L') {
        s32 mode;

        ctx->stream_endian = (u8)hdr->mode_and_endian >> 7;
        mode = hdr->mode_and_endian & 0x7F;
        ctx->mode = mode;
        if (mode >= 0 && mode < 3) {
            ctx->status = 0;
            ctx->compressed_size = Codec_ReadEndianU32(ctx, hdr->decompressed_size);
            ctx->decompressed_size = Codec_ReadEndianU32(ctx, hdr->compressed_size);
            return;
        }
        status = -4;
    }
    ctx->status = status;
}

u32 Codec_ReadEndianU32(void *stream_ctx, u32 raw_word) {
    InputEdStreamContext *ctx = stream_ctx;

    if (ctx->stream_endian != ctx->host_endian) {
        return (raw_word >> 0x18)
            + ((raw_word >> 8) & 0xFF00U)
            + ((raw_word & 0xFF00U) << 8)
            + (raw_word << 0x18);
    }
    return raw_word;
}

s32 Codec_GetEdDecompressedSize(s32 src_addr) {
    InputEdStreamContext ctx;

    ctx.src = (OpaquePtr)(uintptr_t)(u32)(src_addr);
    ctx.host_endian = 1;
    Codec_ParseEdHeader(&ctx);
    return (ctx.status == 0) ? (s32)ctx.decompressed_size : 0;
}

s32 Codec_GetEdCompressedSize(s32 src_addr) {
    InputEdStreamContext ctx;

    ctx.src = (OpaquePtr)(uintptr_t)(u32)(src_addr);
    ctx.host_endian = 1;
    Codec_ParseEdHeader(&ctx);
    return (ctx.status == 0) ? (s32)ctx.compressed_size : 0;
}

s32 Codec_DecompressEdToBuffer(u32 dst_addr, s32 src_addr) {
    InputEdStreamContext ctx;

    ctx.dst = (OpaquePtr)(uintptr_t)(u32)((s32)dst_addr);
    ctx.src = (OpaquePtr)(uintptr_t)(u32)(src_addr);
    ctx.host_endian = 1;
    Codec_DecompressEdStream((OpaquePtr)(&ctx));
    return ctx.status == 0;
}
