///                                                                           
/// Langulus::Module::Assets::Images                                          
/// Copyright (c) 2016 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Image.hpp"
#include "DecodedImage.hpp"
#include <Langulus/Factory.hpp>
#include <map>


///                                                                           
///   Image reading, writing, and generation module                           
struct ImageLibrary final : Things::ArtModule {
   using CTTI_Abstract  = No;
   using CTTI_Bases     = Things::ArtModule;
   using CTTI_Ability   = Verbs::Create;

private:
   // Image library                                                     
   TFactoryUnique<Image> mImages;
   std::map<std::string, DecodedImage> mSources;

public:
   ImageLibrary(Runtime*, Neat const&);
   DecodedImage const& Load(Path const&);

   void Create(Verb&);
   void Teardown();
   void RequestGarbageCollection() {}
};

