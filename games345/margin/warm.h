// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace ms3edge {
void warm(const char* roms,bool test=false);
bool worker(const char* handle);
bool cancelled();
}
