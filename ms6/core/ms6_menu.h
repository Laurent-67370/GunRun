// Metal Slug 6, --wide only: between ta_vtx.cpp (who finds the 2D screens) and ms6_wide.inc (who makes their sides)
#pragma once
#include <vector>
struct Ms6MenuQuad { unsigned addr; int x, y, w, h, u, v; };	// in texels; a 256x256 VQ picture in video memory
// Video memory address of the part made for that side and that 256 lines from the top of the picture; 0: none, 1: leave the sides black
unsigned ms6_wide_menu_side(const std::vector<Ms6MenuQuad>& quads, int top, int height, int side, int row);
