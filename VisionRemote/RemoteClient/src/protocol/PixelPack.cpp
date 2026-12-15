/**
 * @file PixelPack.cpp
 * @brief RFC 1951 固定霍夫曼 raw deflate。只服务桌面像素，不链接 zlib
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PixelPack.h"

#include <cstring>

namespace Vision {

namespace {

const int kHashBits = 15;
const int kHashSize = 1 << kHashBits;
const int kMaxChain = 48;
const int kNice = 64;

const int kLenBase[29] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
};
const int kLenExtra[29] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
};
const int kDistBase[30] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
};
const int kDistExtra[30] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
};

unsigned reverseBits(unsigned code, int len)
{
    unsigned out = 0;
    for (int i = 0; i < len; ++i) {
        out = (out << 1) | (code & 1u);
        code >>= 1;
    }
    return out;
}

struct Tables {
    unsigned litCode[288];
    unsigned litLen[288];
    unsigned distCode[32];
    int litFirst[16];
    int litCount[16];
    int litIndex[288];
    int distFirst;
    bool ready;

    Tables()
        : distFirst(0)
        , ready(false)
    {
        std::memset(litCode, 0, sizeof(litCode));
        std::memset(litLen, 0, sizeof(litLen));
        std::memset(distCode, 0, sizeof(distCode));
        std::memset(litFirst, 0, sizeof(litFirst));
        std::memset(litCount, 0, sizeof(litCount));
        std::memset(litIndex, 0, sizeof(litIndex));
        unsigned lens[288];
        for (int i = 0; i <= 143; ++i) {
            lens[i] = 8;
        }
        for (int i = 144; i <= 255; ++i) {
            lens[i] = 9;
        }
        for (int i = 256; i <= 279; ++i) {
            lens[i] = 7;
        }
        for (int i = 280; i <= 287; ++i) {
            lens[i] = 8;
        }
        unsigned blCount[16];
        std::memset(blCount, 0, sizeof(blCount));
        for (int i = 0; i < 288; ++i) {
            blCount[lens[i]] += 1;
        }
        unsigned next[16];
        std::memset(next, 0, sizeof(next));
        unsigned code = 0;
        blCount[0] = 0;
        for (int bits = 1; bits <= 15; ++bits) {
            code = (code + blCount[bits - 1]) << 1;
            next[bits] = code;
        }
        int order[16];
        std::memset(order, 0, sizeof(order));
        for (int bits = 1; bits <= 15; ++bits) {
            litFirst[bits] = static_cast<int>(next[bits]);
            litCount[bits] = 0;
        }
        for (int n = 0; n < 288; ++n) {
            const unsigned len = lens[n];
            if (len == 0) {
                continue;
            }
            const unsigned assigned = next[len]++;
            litCode[n] = reverseBits(assigned, static_cast<int>(len));
            litLen[n] = len;
            litIndex[litCount[len]++] = n;
        }
        distFirst = 0;
        for (int i = 0; i < 32; ++i) {
            distCode[i] = reverseBits(static_cast<unsigned>(i), 5);
        }
        ready = true;
    }
};

const Tables& tables()
{
    static Tables one;
    return one;
}

struct Writer {
    std::vector<unsigned char>* out;
    unsigned buf;
    int bits;

    explicit Writer(std::vector<unsigned char>* dst)
        : out(dst)
        , buf(0)
        , bits(0)
    {
    }

    void put(unsigned code, int n)
    {
        buf |= code << bits;
        bits += n;
        while (bits >= 8) {
            out->push_back(static_cast<unsigned char>(buf & 0xffu));
            buf >>= 8;
            bits -= 8;
        }
    }

    void finish()
    {
        if (bits > 0) {
            out->push_back(static_cast<unsigned char>(buf & 0xffu));
            buf = 0;
            bits = 0;
        }
    }
};

int lengthSymbol(int length, int* extra, int* extraBits)
{
    for (int i = 28; i >= 0; --i) {
        if (length >= kLenBase[i]) {
            *extra = length - kLenBase[i];
            *extraBits = kLenExtra[i];
            return 257 + i;
        }
    }
    *extra = 0;
    *extraBits = 0;
    return 257;
}

int distanceSymbol(int dist, int* extra, int* extraBits)
{
    for (int i = 29; i >= 0; --i) {
        if (dist >= kDistBase[i]) {
            *extra = dist - kDistBase[i];
            *extraBits = kDistExtra[i];
            return i;
        }
    }
    *extra = 0;
    *extraBits = 0;
    return 0;
}

int matchAt(const unsigned char* src, int pos, int from, int maxLen, int size)
{
    int n = 0;
    const int room = size - pos;
    if (maxLen > room) {
        maxLen = room;
    }
    if (maxLen > 258) {
        maxLen = 258;
    }
    while (n < maxLen && src[from + n] == src[pos + n]) {
        ++n;
    }
    return n;
}

struct Reader {
    const unsigned char* data;
    size_t size;
    size_t at;
    unsigned buf;
    int bits;

    Reader(const unsigned char* src, size_t n)
        : data(src)
        , size(n)
        , at(0)
        , buf(0)
        , bits(0)
    {
    }

    bool take(int n, unsigned* value)
    {
        while (bits < n) {
            if (at >= size) {
                return false;
            }
            buf |= static_cast<unsigned>(data[at++]) << bits;
            bits += 8;
        }
        *value = buf & ((1u << n) - 1u);
        buf >>= n;
        bits -= n;
        return true;
    }
};

int decodeLit(Reader* in, const Tables& tab)
{
    unsigned code = 0;
    for (int len = 1; len <= 9; ++len) {
        unsigned bit = 0;
        if (!in->take(1, &bit)) {
            return -1;
        }
        code = (code << 1) | bit;
        if (tab.litCount[len] <= 0) {
            continue;
        }
        const int first = tab.litFirst[len];
        const int last = first + tab.litCount[len] - 1;
        const int got = static_cast<int>(code);
        if (got >= first && got <= last) {
            return tab.litIndex[got - first];
        }
    }
    return -1;
}

int decodeDist(Reader* in)
{
    unsigned code = 0;
    for (int i = 0; i < 5; ++i) {
        unsigned bit = 0;
        if (!in->take(1, &bit)) {
            return -1;
        }
        code = (code << 1) | bit;
    }
    return static_cast<int>(code);
}

}

bool PixelPack::deflate(const unsigned char* src, size_t size, std::vector<unsigned char>* out)
{
    if (!out) {
        return false;
    }
    out->clear();
    if (size > 0 && !src) {
        return false;
    }
    const Tables& tab = tables();
    Writer w(out);
    w.put(1, 1);
    w.put(1, 2);
    if (size == 0) {
        w.put(tab.litCode[256], static_cast<int>(tab.litLen[256]));
        w.finish();
        return true;
    }
    std::vector<int> head(static_cast<size_t>(kHashSize), -1);
    std::vector<int> prev(size, -1);
    const int n = static_cast<int>(size);
    int pos = 0;
    while (pos < n) {
        int bestLen = 1;
        int bestDist = 0;
        if (pos + 2 < n) {
            const unsigned hash = (static_cast<unsigned>(src[pos]) << 10)
                ^ (static_cast<unsigned>(src[pos + 1]) << 5)
                ^ static_cast<unsigned>(src[pos + 2]);
            const int slot = static_cast<int>(hash & (kHashSize - 1));
            int from = head[static_cast<size_t>(slot)];
            int chain = 0;
            while (from >= 0 && chain < kMaxChain && pos - from <= 32768) {
                const int len = matchAt(src, pos, from, bestLen < kNice ? 258 : bestLen, n);
                if (len > bestLen) {
                    bestLen = len;
                    bestDist = pos - from;
                    if (bestLen >= kNice) {
                        break;
                    }
                }
                from = prev[static_cast<size_t>(from)];
                ++chain;
            }
            prev[static_cast<size_t>(pos)] = head[static_cast<size_t>(slot)];
            head[static_cast<size_t>(slot)] = pos;
        }
        if (bestLen >= 3 && bestDist > 0) {
            int extra = 0;
            int extraBits = 0;
            const int sym = lengthSymbol(bestLen, &extra, &extraBits);
            w.put(tab.litCode[sym], static_cast<int>(tab.litLen[sym]));
            if (extraBits > 0) {
                w.put(static_cast<unsigned>(extra), extraBits);
            }
            const int dsym = distanceSymbol(bestDist, &extra, &extraBits);
            w.put(tab.distCode[dsym], 5);
            if (extraBits > 0) {
                w.put(static_cast<unsigned>(extra), extraBits);
            }
            for (int i = 1; i < bestLen && pos + i + 2 < n; ++i) {
                const int at = pos + i;
                const unsigned hash = (static_cast<unsigned>(src[at]) << 10)
                    ^ (static_cast<unsigned>(src[at + 1]) << 5)
                    ^ static_cast<unsigned>(src[at + 2]);
                const int slot = static_cast<int>(hash & (kHashSize - 1));
                prev[static_cast<size_t>(at)] = head[static_cast<size_t>(slot)];
                head[static_cast<size_t>(slot)] = at;
            }
            pos += bestLen;
        } else {
            const unsigned lit = src[pos];
            w.put(tab.litCode[lit], static_cast<int>(tab.litLen[lit]));
            pos += 1;
        }
    }
    w.put(tab.litCode[256], static_cast<int>(tab.litLen[256]));
    w.finish();
    return !out->empty();
}

bool PixelPack::inflate(const unsigned char* src, size_t size, size_t expect, std::vector<unsigned char>* out)
{
    if (!out || expect > 64u * 1024u * 1024u) {
        return false;
    }
    out->clear();
    out->reserve(expect);
    if (size == 0 || !src) {
        return false;
    }
    const Tables& tab = tables();
    Reader in(src, size);
    unsigned bfinal = 0;
    do {
        unsigned btype = 0;
        if (!in.take(1, &bfinal) || !in.take(2, &btype) || btype != 1) {
            return false;
        }
        for (;;) {
            const int sym = decodeLit(&in, tab);
            if (sym < 0) {
                return false;
            }
            if (sym < 256) {
                if (out->size() >= expect) {
                    return false;
                }
                out->push_back(static_cast<unsigned char>(sym));
                continue;
            }
            if (sym == 256) {
                break;
            }
            if (sym > 285) {
                return false;
            }
            const int li = sym - 257;
            unsigned extra = 0;
            if (kLenExtra[li] > 0 && !in.take(kLenExtra[li], &extra)) {
                return false;
            }
            const int length = kLenBase[li] + static_cast<int>(extra);
            const int di = decodeDist(&in);
            if (di < 0 || di > 29) {
                return false;
            }
            extra = 0;
            if (kDistExtra[di] > 0 && !in.take(kDistExtra[di], &extra)) {
                return false;
            }
            const int dist = kDistBase[di] + static_cast<int>(extra);
            if (dist <= 0 || static_cast<size_t>(dist) > out->size()) {
                return false;
            }
            if (out->size() + static_cast<size_t>(length) > expect) {
                return false;
            }
            const size_t from = out->size() - static_cast<size_t>(dist);
            for (int i = 0; i < length; ++i) {
                out->push_back((*out)[from + static_cast<size_t>(i)]);
            }
        }
    } while (bfinal == 0);
    return out->size() == expect;
}

}
