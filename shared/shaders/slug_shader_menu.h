// SPDX-License-Identifier: GPL-3.0-only
// The menu's Shader row and the shaders' own pages for 1, 2 and X: slug_shader_list.h's, as 3, 4 and 5 have them.
//
//   MenuConfig mc;                       // kept by the glue: it is changed when the shaders change
//   ... features, value, setValue, defaultValue ...
//   slug::AddShaderRows(mc, menu);       // after those, before recomp::layout::Tabbed. The row comes first on the
//   Display
//                                        // page; the features there keep their numbers in the glue's own value and
//                                        setValue
//   menu.Configure(mc);
//   on opening:                          if (slug::RefreshShaderRows(mc, true)) menu.Configure(mc);  menu.Open();
//   slug::NoteShader(); after Menu::Buttons and Menu::Mouse: Chosen::Command: slug::ShaderCommand(chosen.id);
//                                        always: if (slug::RefreshShaderRows(mc, false)) menu.Configure(mc);
//   Reset all options:                   slug::ResetShader();
//   to draw it:                          slug::DrawMenu(menu, ...) in place of menu.Draw(...)
#pragma once
#include "menu.h"

namespace slug {
void AddShaderRows(recomp::MenuConfig &mc, recomp::Menu &menu);
// true: mc changed (opening: the shaders folders looked through again)
bool RefreshShaderRows(recomp::MenuConfig &mc, bool opening);
bool ShaderCommand(int command); // true: it was one of these rows
void NoteShader();               // says why a shader chosen isn't drawn, if one isn't
void ResetShader();              // Off
void DrawMenu(const recomp::Menu &menu, uint32_t *pixels, int width, int height);
} // namespace slug
