#pragma once
#include <ft2build.h>
#include <stdexcept>

#include FT_FREETYPE_H
class FontLoader {
    public:
    static void loadFont() {
        FT_Library library;
        FT_Face face;

        if (FT_Init_FreeType(&library))
            throw std::runtime_error("FreeType failed");

        if (FT_New_Face(
                library,
                "fonts/Roboto-Regular.ttf",
                0,
                &face))
        {
            FT_Done_FreeType(library);
            throw std::runtime_error("Font loading failed");
        }

        FT_Set_Pixel_Sizes(face, 0, 24);
    }
};
