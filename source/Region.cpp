/// SPDX-License-Identifier: GPL-3.0-or-later
#include <Langulus/Text.hpp>
#include <Langulus/Math/Tags.hpp>
#include "DecodedImage.hpp"
#include <cmath>
#include <cstring>

namespace {
   uint32_t Coordinate(Tag const& pair, size_t i) {
      LglsAssert(pair.GetCount() == 2, "Atlas tags need two pixel coordinates");
      double value;
      if (pair.IsExact<Real>())
         value = pair.AsAt<Real>(i);
      else if (pair.IsExact<int>())
         value = pair.AsAt<int>(i);
      else if (pair.IsExact<uint32_t>())
         value = pair.AsAt<uint32_t>(i);
      else
         throw Exception("Expected numeric atlas coordinates");
      LglsAssert(value >= 0 and value <= UINT32_MAX and value == std::trunc(value),
         "Atlas coordinates must be non-negative whole pixels");
      return static_cast<uint32_t>(value);
   }
}

DecodedImage DecodedImage::Region(Neat const& desc) const {
   const auto place = desc.GetTag<Tags::Place>();
   const auto size = desc.GetTag<Tags::Size>();
   if (not place and not size)
      return *this;  // Bytes shares its allocation.
   LglsAssert(place and size and not desc.GetTag<Tags::Place>(1)
      and not desc.GetTag<Tags::Size>(1), "Expected one place(x,y) and one size(w,h)");

   const auto x = Coordinate(*place, 0), y = Coordinate(*place, 1);
   const auto w = Coordinate(*size, 0), h = Coordinate(*size, 1);
   LglsAssert(w and h and x <= view.mWidth and y <= view.mHeight
      and w <= view.mWidth - x and h <= view.mHeight - y, "Atlas region outside image");

   const auto bpp = view.GetPixelBytesize();
   const auto pixelCount = uint64_t(view.mWidth) * view.mHeight;
   LglsAssert(bpp and pixelCount == pixels.GetCount() / bpp and pixels.GetCount() % bpp == 0,
      "Expected packed pixel rows");
   const auto rowBytes = w * bpp;
   DecodedImage result {view, {}};
   result.view.mWidth = w;
   result.view.mHeight = h;
   result.pixels.New(h * rowBytes);
   for (size_t row = 0; row < h; ++row) {
      const auto offset = ((y + row) * view.mWidth + x) * bpp;
      std::memcpy(result.pixels.GetRaw() + row * rowBytes, pixels.GetRaw() + offset, rowBytes);
   }
   return result;
}
