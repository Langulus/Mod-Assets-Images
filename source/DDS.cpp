/// SPDX-License-Identifier: GPL-3.0-or-later
#include "DecodedImage.hpp"
#include <algorithm>
#include <cstring>
#define BCDECDEF static inline
#define BCDEC_IMPLEMENTATION
#include "../third_party/bcdec/bcdec.h"

void DecodedImage::ReadDDS(Things::File const& file) {
   auto reader = file.NewReader();
   // DDS magic, DDS_HEADER and DDS_HEADER_DXT10 (little-endian DWORDs).
   uint8_t header[4 + 124 + 20];
   auto bytes = Bytes::FromBytes(header, sizeof header);
   LglsAssert(reader->Read(bytes) == sizeof header, "Incomplete DDS header: ", file.GetFilePath());
   const auto word = [&](size_t i) -> uint32_t {
      return uint32_t(header[i]) | (uint32_t(header[i+1]) << 8)
         | (uint32_t(header[i+2]) << 16) | (uint32_t(header[i+3]) << 24);
   };
   LglsAssert(std::memcmp(header, "DDS ", 4) == 0 and word(4) == 124 and word(76) == 32,
      "Invalid DDS header: ", file.GetFilePath());
   LglsAssert((word(80) & 4) and std::memcmp(header + 84, "DX10", 4) == 0 and word(128) == 98,
      "Only DX10 BC7_UNORM DDS is supported: ", file.GetFilePath());
   LglsAssert(word(132) == 3 and word(140) == 1 and not (word(136) & 4)
      and not (word(112) & 0x20fe00) and word(24) <= 1, "Expected a single 2D DDS texture");

   const auto w = word(16), h = word(12);
   // D3D11's 2D texture limit also bounds all image and block offsets.
   LglsAssert(w and h and w <= 16384 and h <= 16384, "Invalid DDS dimensions");
   const auto blocksWide = (w + 3) / 4, blocksHigh = (h + 3) / 4;
   const size_t blockPitch = blocksWide * BCDEC_BC7_BLOCK_SIZE;
   LglsAssert(file.GetBytesize() >= sizeof header + blockPitch * blocksHigh,
      "Truncated DDS base level: ", file.GetFilePath());

   view.mWidth = w;
   view.mHeight = h;
   view.mFormat = MetaOf<RGBA>();
   pixels.New(size_t(w) * h * 4);
   Bytes blocks;
   blocks.New(blockPitch);
   for (uint32_t by = 0; by < blocksHigh; ++by) {
      LglsAssert(reader->Read(blocks) == blockPitch, "Incomplete DDS block row");
      for (uint32_t bx = 0; bx < blocksWide; ++bx) {
         uint8_t tile[4][4 * 4];
         bcdec_bc7(blocks.GetRaw() + bx * BCDEC_BC7_BLOCK_SIZE, tile, sizeof tile[0]);
         for (uint32_t dy = 0; dy < std::min(4u, h - by * 4); ++dy) {
            const auto offset = ((by * 4 + dy) * w + bx * 4) * 4;
            std::memcpy(pixels.GetRaw() + offset, tile[dy], std::min(4u, w - bx * 4) * 4);
         }
      }
   }
}
