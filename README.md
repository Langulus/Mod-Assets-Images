# Mod-Assets-Images

Load `FileSystem` and `AssetsImages`, then use `Image` with a path relative to
the image library (by default `data/assets/images/` on disk). Stage source
files unchanged, keeping any subdirectories used in the path.

```flow
Image("symbol.dds")
Image("common/art/1920x1080/02_Gamble/DDS/du_cardbags_big_2.dds", place(671, 0), size(334, 446))
Image("credit.png", place(11, 1), size(25, 41))
```

`place(x, y)` and `size(width, height)` are `Tags::Place` and `Tags::Size`
**inside the Image descriptor**. Supply both or neither. Coordinates are
whole pixels from the top left; width and height must be positive, and the
entire rectangle must fit. There is no padding, resizing, or block-alignment
requirement. An atlas is decoded once per library and its regions have their
own tightly packed rows in `Tags::Color`.

The image factory reserves 992 uninitialized `Image` slots on its first
hive page. This avoids a framework shutdown leak when a second page is
allocated; it does not preload any pixels. More than 992 distinct live
images can still trigger the bug. The reserve is per factory, not global.

* **DDS:** single 2D DX10 texture, `DXGI_FORMAT_BC7_UNORM` (98), up to
  16384 pixels per side. Decodes the base level to RGBA8; lower mip levels
  are not read. Legacy FourCCs, other DXGI formats (including sRGB), arrays,
  cubes and volumes are not supported. BC7 blocks are decoded by the
  unmodified [bcdec v0.985 header](https://github.com/iOrange/bcdec/blob/80859ed3b7afb1c527a2a99d70c61457bea72d0c/bcdec.h)
  in `third_party/bcdec/` (MIT or Unlicense; license in header).
* **PNG:** uses libpng as before. Cropping copies pixels in the decoded
  format, including alpha when present; it does not force RGBA conversion.

`LangulusModAssetsImagesTest` includes reflected Flow loads, edge blocks,
alpha, multiple crops from a single atlas, RGB PNG row stride, and rejection
of unsupported/truncated DDS and invalid rectangles.
