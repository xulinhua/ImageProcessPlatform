/**
 * @file PixelPack.h
 * @brief 桌面像素的原始 deflate。文字和重复行比 JPEG 小，且不改颜色
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_REMOTE_PIXEL_PACK_H
#define VISION_REMOTE_PIXEL_PACK_H

#include <cstddef>
#include <vector>

namespace Vision {

/**
 * @class PixelPack
 * @brief 只发固定霍夫曼的 raw deflate，不带 zlib 头。两端用同一份代码
 */
class PixelPack {
public:
    /** @brief 压缩。空输入也给出合法块 */
    static bool deflate(const unsigned char* src, size_t size, std::vector<unsigned char>* out);
    /**
     * @brief 解压到正好 expect 字节。长度不对或码流坏了返回 false
     */
    static bool inflate(const unsigned char* src, size_t size, size_t expect, std::vector<unsigned char>* out);
};

}

#endif
