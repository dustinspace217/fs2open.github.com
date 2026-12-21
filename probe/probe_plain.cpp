// Does this runtime's operator new call a handler set with std::set_new_handler? No MFC here.
#include <cstdint>
#include <cstdio>
#include <new>

static int calls = 0;

static void handler()
{
	++calls;
	std::set_new_handler(nullptr);
	throw std::bad_alloc();
}

int main()
{
	volatile size_t huge = SIZE_MAX / 2;

	std::set_new_handler(handler);
	try {
		char* p = new char[huge];
		std::printf("throwing new: returned %s\n", p ? "non-null" : "null");
	} catch (const std::bad_alloc&) {
		std::printf("throwing new: caught std::bad_alloc\n");
	}
	std::printf("throwing new: handler calls = %d\n", calls);

	calls = 0;
	std::set_new_handler(handler);
	try {
		char* q = new (std::nothrow) char[huge];
		std::printf("nothrow new: returned %s\n", q ? "non-null" : "null");
	} catch (...) {
		std::printf("nothrow new: threw\n");
	}
	std::printf("nothrow new: handler calls = %d\n", calls);
	return 0;
}
