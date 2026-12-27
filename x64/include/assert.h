#undef assert
#ifdef NDEBUG
#define assert(x) ((void)0)
#else
void abort(void) __attribute__((noreturn));
#define assert(x) ((x) ? (void)0 : abort())
#endif
