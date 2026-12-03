/// SPDX-License-Identifier: GPL-3.0-or-later
#include <Langulus/CppAPI/Image.hpp>
#include <Langulus/Testing.hpp>
#include <array>
#include <fstream>

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
using namespace Langulus;

namespace {
   // A 7x5 surface: four solid mode-6 blocks, partial on the right/bottom.
   auto Atlas() {
      std::array<uint8_t, 148 + 64> dds {};
      const auto word = [&](size_t at, uint32_t v) {
         for (int i = 0; i < 4; ++i)
            dds[at+i] = static_cast<uint8_t>(v >> (8*i));
      };
      std::memcpy(dds.data(), "DDS ", 4);
      word(4, 124); word(8, 0x81007); word(12, 5); word(16, 7); word(20, 64);
      word(76, 32); word(80, 4); std::memcpy(dds.data()+84, "DX10", 4);
      word(108, 0x1000); word(128, 98); word(132, 3); word(140, 1);
      constexpr uint8_t endpoints[][8] = {
         {0xc0,0xff,0x1f,0x00,0x00,0x00,0xfe,0x7f},
         {0x40,0x00,0xe0,0xff,0x07,0x00,0xfe,0x7f},
         {0x40,0x00,0x00,0x00,0xf8,0xff,0xff,0x7f},
         {0x40,0x10,0x08,0x08,0x04,0x83,0x21,0x10}
      };
      for (size_t block = 0; block < 4; ++block)
         std::memcpy(dds.data()+148+block*16, endpoints[block], 8);
      return dds;
   }

   void Fixture(const char* name, auto const& bytes, size_t count) {
      std::ofstream out(std::string("data/assets/images/") + name, std::ios::binary);
      REQUIRE(out.write(reinterpret_cast<const char*>(bytes.data()), count).good());
   }

   Things::Image const& Load(Things::Thing& root, Flow::Code const& code) {
      auto child = root.CreateChild();
      auto parsed = code.Parse();
      REQUIRE(parsed.GetCount() == 1);
      const auto& recipe = parsed.As<Recipe>();
      auto parts = child->CreatePartToken(recipe.GetTarget().GetName(), Absorb, recipe.GetDescriptor());
      REQUIRE(parts.GetCount() == 1);
      auto image = dynamic_cast<Things::Image*>(child->GetPartMeta(MetaDataOf<Things::Image>()));
      REQUIRE(image != nullptr);
      return *image;
   }

   Bytes const& Pixels(Things::Image const& image) {
      auto data = image.GetData<Tags::Color>();
      REQUIRE(data);
      return data->As<Bytes>();
   }
}

TEST_CASE("Flow images decode BC7 and crop both DDS and PNG in pixel coordinates") {
   auto dds = Atlas();
   Fixture("atlas.DDS", dds, dds.size());
   auto root = Things::Thing::Root<false>("FileSystem", "AssetsImages");

   const auto& full = Load(root, R"(Image("atlas.DDS"))");
   REQUIRE(full.GetView().mWidth == 7);
   REQUIRE(full.GetView().mHeight == 5);
   REQUIRE(full.GetFormat() == MetaOf<Math::RGBA>());
   REQUIRE(Pixels(full).GetCount() == 7*5*4);
   const auto& tile = Load(root, R"(Image("atlas.DDS", place(3, 3), size(2, 2)))");
   REQUIRE(tile.GetView().mWidth == 2);
   REQUIRE(tile.GetView().mHeight == 2);
   const uint8_t expected[] = {254,0,0,254, 0,254,0,254, 0,0,254,254, 64,128,192,32};
   REQUIRE(Pixels(tile).GetCount() == sizeof expected);
   CHECK(std::memcmp(Pixels(tile).GetRaw(), expected, sizeof expected) == 0);
   const auto& edge = Load(root, R"(Image("atlas.DDS", place(6, 4), size(1, 1)))");
   REQUIRE(Pixels(edge).GetCount() == 4);
   CHECK(std::memcmp(Pixels(edge).GetRaw(), expected + 12, 4) == 0);

   const auto& png = Load(root, R"(Image("pattern.png", place(1, 0), size(1, 2)))");
   REQUIRE(png.GetView().mWidth == 1);
   REQUIRE(png.GetView().mHeight == 2);
   REQUIRE(png.GetFormat() == MetaOf<Math::RGB>());
   const uint8_t column[] = {34,177,76, 255,255,255};
   REQUIRE(Pixels(png).GetCount() == sizeof column);
   CHECK(std::memcmp(Pixels(png).GetRaw(), column, sizeof column) == 0);
}

TEST_CASE("Invalid DDS inputs and atlas regions do not silently become whole images") {
   auto dds = Atlas();
   Fixture("truncated.dds", dds, dds.size() - 1);
   dds[128] = 28; // DXGI_FORMAT_R8G8B8A8_UNORM, not BC7
   Fixture("unsupported.dds", dds, dds.size());
   auto root = Things::Thing::Root<false>("FileSystem", "AssetsImages");
   for (Flow::Code code : {
      R"(Image("truncated.dds"))", R"(Image("unsupported.dds"))",
      R"(Image("pattern.png", place(0, 0)))", R"(Image("pattern.png", size(1, 2)))",
      R"(Image("pattern.png", place(0, 0), size(0, 1)))",
      R"(Image("pattern.png", place(1, 1), size(1, 2)))",
      R"(Image("pattern.png", place(0.5, 0), size(1, 2)))"}) {
      const auto parsed = code.Parse();
      const auto& recipe = parsed.As<Recipe>();
      CHECK_THROWS(root.CreatePartToken(recipe.GetTarget().GetName(), Absorb, recipe.GetDescriptor()));
   }
}

TEST_CASE("Image library unloads with more than 32 distinct atlas regions") {
   const auto dds = Atlas();
   Fixture("capacity.dds", dds, dds.size());
   auto root = Things::Thing::Root<false>("FileSystem", "AssetsImages");
   for (unsigned i = 0; i < 34; ++i) {
      const auto code = "Image(\"capacity.dds\", place(" + std::to_string(i % 7)
         + ", " + std::to_string(i / 7) + "), size(1, 1))";
      const auto& image = Load(root, Flow::Code {Text::FromText(code.data(), code.size())});
      REQUIRE(Pixels(image).GetCount() == 4);
   }
}
#endif
