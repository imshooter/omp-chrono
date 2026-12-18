#include "amx.hpp"

namespace chrono::amx {

namespace {

enum Export {
	ExportGetAddr = 13,
	ExportGetString = 17,
	ExportRegister = 33,
	ExportSetString = 37,
	ExportStrLen = 39
};

using GetAddrFunction = int(AMXAPI*)(AMX*, cell, cell**);
using GetStringFunction = int(AMXAPI*)(char*, const cell*, int, size_t);
using RegisterFunction = int(AMXAPI*)(AMX*, const AMX_NATIVE_INFO*, int);
using SetStringFunction = int(AMXAPI*)(cell*, const char*, int, int, size_t);
using StrLenFunction = int(AMXAPI*)(const cell*, int*);

void* const* functions = nullptr;

template <typename Function>
Function entry(Export index) {
	return reinterpret_cast<Function>(functions[index]);
}

}

void use(void* const* table) {
	functions = table;
}

int GetAddr(AMX* amx, cell address, cell** physical) {
	return entry<GetAddrFunction>(ExportGetAddr)(amx, address, physical);
}

int GetString(char* destination, const cell* source, int wide, size_t size) {
	return entry<GetStringFunction>(ExportGetString)(destination, source, wide, size);
}

int Register(AMX* amx, const AMX_NATIVE_INFO* natives, int count) {
	return entry<RegisterFunction>(ExportRegister)(amx, natives, count);
}

int SetString(cell* destination, const char* source, int pack, int wide, size_t size) {
	return entry<SetStringFunction>(ExportSetString)(destination, source, pack, wide, size);
}

int StrLen(const cell* text, int* length) {
	return entry<StrLenFunction>(ExportStrLen)(text, length);
}

}
