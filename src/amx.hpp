#pragma once

#include <cstddef>

#if defined _WIN32
	#include <malloc.h>
#endif

#include <amx/amx.h>

namespace chrono::amx {

/**
 * @brief      Takes the AMX functions of the server, from the table open.mp's Pawn component and
 *             SA-MP hand to plugins in the same order, so the component and the plugin read scripts
 *             alike.
 */
void use(void* const* table);

int GetAddr(AMX* amx, cell address, cell** physical);
int GetString(char* destination, const cell* source, int wide, size_t size);
int Register(AMX* amx, const AMX_NATIVE_INFO* natives, int count);
int SetString(cell* destination, const char* source, int pack, int wide, size_t size);
int StrLen(const cell* text, int* length);

}
