#include "psx_compat.h"
#include "Utils.h"
#include <stdarg.h>

void DebugOut(const char* fmt, ...)
{
	(void)fmt;
}

vector<string> split(string line, string delimeter)
{
	vector<string> tokens;
	size_t last = 0; size_t next = 0;
	while ((next = line.find(delimeter, last)) != string::npos)
	{
		tokens.push_back(line.substr((unsigned)last, (unsigned)(next - last)));
		last = next + 1;
	}
	tokens.push_back(line.substr((unsigned)last));

	return tokens;
}

wstring ToWSTR(string st)
{
	return st;
}

LPCWSTR ToLPCWSTR(string st)
{
	unsigned len = st.size();
	char* copy = new char[len + 1];
	for (unsigned i = 0; i < len; i++) copy[i] = st[i];
	copy[len] = 0;
	return copy;
}
