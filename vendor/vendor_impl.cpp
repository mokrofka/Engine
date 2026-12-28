
#define NO_OPTIMIZE_BEGIN _Pragma("clang optimize off")
#define NO_OPTIMIZE_END _Pragma("clang optimize on")


NO_OPTIMIZE_BEGIN

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#define IMGUI_DISABLE_STB_TRUETYPE_IMPLEMENTATION
#include "imgui/imgui_impl.cpp"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

NO_OPTIMIZE_END








