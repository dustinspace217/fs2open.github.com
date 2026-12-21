// In a program that uses MFC: which handler does a failed new reach, and what does it throw?
#include <afxwin.h>

#include <cstdint>
#include <cstdio>
#include <new>

static int std_calls = 0;
static int afx_calls = 0;

static void std_handler()
{
	++std_calls;
	std::set_new_handler(nullptr);
	throw std::bad_alloc();
}

static int afx_handler(size_t)
{
	++afx_calls;
	return 0;
}

static void try_new(const char* label)
{
	volatile size_t huge = SIZE_MAX / 2;
	try {
		char* p = new char[huge];
		std::printf("%s: new returned %s\n", label, p ? "non-null" : "NULL");
	} catch (CMemoryException* e) {
		std::printf("%s: caught CMemoryException*\n", label);
		e->Delete();
	} catch (const std::bad_alloc&) {
		std::printf("%s: caught std::bad_alloc\n", label);
	} catch (...) {
		std::printf("%s: caught something else\n", label);
	}
}

static void try_nothrow(const char* label)
{
	volatile size_t huge = SIZE_MAX / 2;
	try {
		char* p = new (std::nothrow) char[huge];
		std::printf("%s: nothrow new returned %s\n", label, p ? "non-null" : "NULL");
	} catch (CMemoryException* e) {
		std::printf("%s: nothrow new threw CMemoryException*\n", label);
		e->Delete();
	} catch (const std::bad_alloc&) {
		std::printf("%s: nothrow new threw std::bad_alloc\n", label);
	} catch (...) {
		std::printf("%s: nothrow new threw something else\n", label);
	}
}

int main()
{
	if (!AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0)) {
		std::printf("AfxWinInit failed\n");
	}

	const _PNH mfc_default = AfxGetNewHandler();
	std::printf("MFC's own handler at start: %s\n", mfc_default ? "set" : "null");

	try_new("1 nothing installed");

	std::set_new_handler(std_handler);
	std::printf("MFC's own handler after std::set_new_handler: %s\n",
		AfxGetNewHandler() == mfc_default ? "unchanged" : "changed");
	try_new("2 std::set_new_handler installed");
	std::printf("2 std handler calls = %d\n", std_calls);
	std_calls = 0;
	std::set_new_handler(std_handler);
	try_nothrow("3 std::set_new_handler installed");
	std::printf("3 std handler calls = %d\n", std_calls);
	std::set_new_handler(nullptr);

	AfxSetNewHandler(afx_handler);
	try_new("4 AfxSetNewHandler installed, handler returns 0");
	std::printf("4 Afx handler calls = %d, std handler calls = %d\n", afx_calls, std_calls);
	afx_calls = 0;
	try_nothrow("5 AfxSetNewHandler installed, handler returns 0");
	std::printf("5 Afx handler calls = %d\n", afx_calls);
	AfxSetNewHandler(mfc_default);
	return 0;
}
