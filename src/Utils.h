#pragma once

#include "psx_compat.h"

using namespace std;

void DebugOut(const char* fmt, ...);

vector<string> split(string line, string delimeter = "\t");
wstring ToWSTR(string st);

LPCWSTR ToLPCWSTR(string st);
