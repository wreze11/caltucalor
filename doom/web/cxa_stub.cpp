// wasm32-wasi bez výjimek: libc++ (operator new) volá při nedostatku paměti __cxa_throw – tady jen skončit.
#include <stdlib.h>
extern "C" void* __cxa_allocate_exception(unsigned long) { abort(); }
extern "C" void __cxa_throw(void*, void*, void (*)(void*)) { abort(); }
