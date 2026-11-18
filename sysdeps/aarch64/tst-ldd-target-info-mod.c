#ifndef name
#define name "fun"
#endif
int fun(void) __asm__(name);
int fun(void) { return 0; }
