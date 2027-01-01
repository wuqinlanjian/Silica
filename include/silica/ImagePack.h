#pragma once

#include "Api.h"
#include "Widget.h"

#include <string>
#include <string_view>

namespace silica::imagepack {

// Maps `src` to a texture path the game renderer understands. Plain texture
// names ("textures/ui/icon") pass through untouched. A source that names an
// image file ("file:ui/logo.png", "ui/logo.png" or an absolute path) is copied
// into the Silica dependency's resource_packs/silica_images directory and
// mapped to its packaged "textures/silica/<hash>" name. Relative source
// paths use the current Context's silica::runtime::RootPath(). Returns false
// while the file is missing; callers should simply retry on a later frame.
SILICA_API bool Resolve(std::string_view src, std::string& texturePath);

// Imports every image file referenced by the tree (Image widgets and Part
// skins) so the resources are on disk before the engine builds its pack stack.
// Call it right after compiling a document; rendering also resolves lazily.
SILICA_API void Warmup(WidgetPtr const& root);

} // namespace silica::imagepack
