///                                                                           
/// Langulus::Module::Assets::Images                                          
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "ImageLibrary.hpp"

#include <Langulus/Annies/Functional/Deepen.hpp>
#include <Langulus/Annies/Functional/Compare.hpp>

LANGULUS_DEFINE_MODULE(
   ImageLibrary, 9, "AssetsImages",
   "Image reading, writing, generation and modification module", "",
   ImageLibrary, Image
)


/// Module construction                                                       
///   @param runtime the runtime that owns the module                         
///   @param desc instructions for configuring the module                     
ImageLibrary::ImageLibrary(Runtime* runtime, Neat const& desc)
   : Downcastable {this}
   , Module       {runtime} {
   VERBOSE_IMAGES("Initializing...");
   // Keep the atlas images on the first hive page: the current THive
   // doesn't release linked pages at teardown. 992 fits the selected RSS.
   mImages.Reserve(992);
   (void) MetaTagOf<Tags::Place>();
   (void) MetaTagOf<Tags::Size>();

   // Extract mesh folder, if any                                       
   // LOCAL (not upstream): ExtractDataAs() resets the output even when the
   // descriptor has no path, so the default folder became "" and          
   // GetFolder threw "Can't interface empty directory path"               
   Path repo = "assets/images";
   Path custom;
   if (not desc.ExtractTag<Tags::Name, Tags::Path>(custom))
      desc.ExtractDataAs(custom);
   if (custom)
      repo = Move(custom);

   try {
      mFolder = GetRuntime()->GetFolder(repo);
   }
   catch (...) {
      Logger::Warning(this, 
         "Can't access image art library folder `", desc,
         "` - either folder is missing, or there's probably "
         "no file system module available. "
         "Image reading/writing won't be available, "
         "but you can still generate images"
      );
   }

   VERBOSE_IMAGES("Initialized");
}

/// First stage destruction                                                   
void ImageLibrary::Teardown() {
   mImages.Teardown();
   mSources.clear();
   mFolder.Reset();
}

DecodedImage const& ImageLibrary::Load(Path const& path) {
   LglsAssert(mFolder, "No image asset folder");
   auto file = mFolder->RelativeFile(path);
   LglsAssert(file and file->Exists(), "Image file not found: ", path);

   // The VFS reuses the File (including its open handle). Atlas regions
   // must reuse its decoded pixels rather than request a second reader.
   const std::string key {Token(file->GetFilePath())};
   if (auto found = mSources.find(key); found != mSources.end())
      return found->second;

   DecodedImage source;
   if (path.GetExtension().Lowercase() == "dds")
      source.ReadDDS(**file);
   else
      LglsAssert(source.ReadPNG(**file), "Could not load PNG: ", path);
   return mSources.emplace(key, std::move(source)).first->second;
}

/// Create/Destroy image assets                                               
///   @param verb the creation/destruction verb                               
void ImageLibrary::Create(Verb& verb) {
   mImages.Create(this, verb);
}