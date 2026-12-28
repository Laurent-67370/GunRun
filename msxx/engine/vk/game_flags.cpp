// Settings of the game's picture that are defined in the Direct3D 12 half of the engine; here for a build without it.
// What each does is explained there: dxbc_translator_fetch.cpp, d3d12/texture_cache.cpp, d3d12/command_processor.cpp.
#include <rex/cvar.h>

REXCVAR_DEFINE_DOUBLE(game_sample_texel_bias, 0.0, "GPU/Shader", "MSXX: bias (texels) added to TILED (resolved-RT) 2D sample coords");
REXCVAR_DEFINE_DOUBLE(game_lowres_tiled_bias, -0.5, "GPU/Shader", "MSXX: bias (texels) added to LOW-RES tiled 2D sample coords (2px fix)");
REXCVAR_DEFINE_UINT32(game_lowres_tiled_max_width, 480, "GPU/Shader", "MSXX: max source width treated as low-res for game_lowres_tiled_bias");
REXCVAR_DEFINE_STRING(game_upscale_filter, "default", "GPU", "MSXX playfield texture filter: default, linear, point");
REXCVAR_DEFINE_INT32(guest_picture_width, 0, "GPU", "Hand on only this many columns from the middle of a 1280 wide picture; 0 = all");
