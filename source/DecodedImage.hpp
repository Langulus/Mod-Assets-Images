/// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Export.hpp"

struct DecodedImage {
   Things::ImageView view;
   Bytes pixels;

   bool ReadPNG(Things::File const&);
   void ReadDDS(Things::File const&);
   DecodedImage Region(Neat const&) const;
};
