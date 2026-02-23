/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   icon_png;
    const int            icon_pngSize = 5434;

    extern const char*   ChakraPetchRegular_ttf;
    const int            ChakraPetchRegular_ttfSize = 78488;

    extern const char*   ChakraPetchBold_ttf;
    const int            ChakraPetchBold_ttfSize = 78384;

    extern const char*   knob_base_svg;
    const int            knob_base_svgSize = 782;

    extern const char*   logo_svg;
    const int            logo_svgSize = 488;

    extern const char*   panel_border_svg;
    const int            panel_border_svgSize = 598;

    extern const char*   background_texture_png;
    const int            background_texture_pngSize = 18930;

    extern const char*   button_power_off_png;
    const int            button_power_off_pngSize = 37358;

    extern const char*   button_power_on_png;
    const int            button_power_on_pngSize = 187305;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 9;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
