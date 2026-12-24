typedef long long __cppparse_int64;
typedef unsigned long long __cppparse_uint64;






struct __crt_locale_pointers;
typedef __crt_locale_pointers* _locale_t;
extern "C" {
int isalpha(int c);
int isdigit(int c);
int isalnum(int c);
int isspace(int c);
int isupper(int c);
int islower(int c);
int isxdigit(int c);
int ispunct(int c);
int isprint(int c);
int iscntrl(int c);
int isgraph(int c);
int toupper(int c);
int tolower(int c);


int _isctype_l(int c, int mask, _locale_t locale);
int _toupper_l(int c, _locale_t locale);
int _tolower_l(int c, _locale_t locale);
}

namespace std {
using ::isalpha; using ::isdigit; using ::isalnum; using ::isspace; using ::isupper; using ::islower;
using ::isxdigit; using ::ispunct; using ::isprint; using ::iscntrl; using ::isgraph; using ::toupper; using ::tolower;
}
typedef __cppparse_uint64 size_t;
typedef __cppparse_int64 ptrdiff_t;
typedef __cppparse_int64 intptr_t;
typedef __cppparse_uint64 uintptr_t;












namespace std {
typedef ::size_t size_t;
typedef ::ptrdiff_t ptrdiff_t;
}
extern "C" {
void* malloc(size_t n);
void* calloc(size_t count, size_t n);
void* realloc(void* p, size_t n);
void free(void* p);
__declspec(noreturn) void abort(void);
__declspec(noreturn) void exit(int code);
int atexit(void (*fn)(void));
int atoi(const char* s);
long atol(const char* s);
double atof(const char* s);
long strtol(const char* s, char** end, int base);
unsigned long strtoul(const char* s, char** end, int base);
double strtod(const char* s, char** end);
float strtof(const char* s, char** end);
int rand(void);
void srand(unsigned seed);
int abs(int v);
long labs(long v);
char* getenv(const char* name);
int system(const char* command);
void qsort(void* base, size_t count, size_t size, int (*compare)(const void*, const void*));


int _mbtowc_l(wchar_t* out, const char* s, size_t n, _locale_t locale);
size_t _mbstowcs_l(wchar_t* dst, const char* src, size_t n, _locale_t locale);
int _wctomb_s_l(int* count, char* out, size_t size, wchar_t c, _locale_t locale);
int ___mb_cur_max_l_func(_locale_t locale);
}





namespace std {
using ::malloc; using ::calloc; using ::realloc; using ::free;
using ::abort; using ::exit; using ::atexit;
using ::atoi; using ::atol; using ::atof; using ::strtol; using ::strtoul; using ::strtod; using ::strtof;
using ::rand; using ::srand; using ::abs; using ::labs; using ::getenv; using ::system; using ::qsort;
}
extern "C" {
void* memcpy(void* dst, const void* src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
void* memset(void* dst, int value, size_t n);
int memcmp(const void* a, const void* b, size_t n);
const void* memchr(const void* p, int c, size_t n);
size_t strlen(const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, size_t n);
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, size_t n);
char* strcat(char* dst, const char* src);
char* strncat(char* dst, const char* src, size_t n);
const char* strchr(const char* s, int c);
const char* strrchr(const char* s, int c);
const char* strpbrk(const char* s, const char* accept);
const char* strstr(const char* s, const char* sub);
char* strerror(int code);
size_t strspn(const char* s, const char* accept);
size_t strcspn(const char* s, const char* reject);

int _strcoll_l(const char* a, const char* b, _locale_t locale);
size_t _strxfrm_l(char* dst, const char* src, size_t n, _locale_t locale);
}


inline void* memchr(void* p, int c, size_t n) { return const_cast<void*>(memchr(static_cast<const void*>(p), c, n)); }
inline char* strchr(char* s, int c) { return const_cast<char*>(strchr(static_cast<const char*>(s), c)); }
inline char* strrchr(char* s, int c) { return const_cast<char*>(strrchr(static_cast<const char*>(s), c)); }
inline char* strpbrk(char* s, const char* accept) { return const_cast<char*>(strpbrk(static_cast<const char*>(s), accept)); }
inline char* strstr(char* s, const char* sub) { return const_cast<char*>(strstr(static_cast<const char*>(s), sub)); }

namespace std {
using ::memcpy; using ::memmove; using ::memset; using ::memcmp; using ::memchr;
using ::strlen; using ::strcmp; using ::strncmp; using ::strcpy; using ::strncpy; using ::strcat; using ::strncat;
using ::strchr; using ::strrchr; using ::strpbrk; using ::strstr; using ::strerror; using ::strspn; using ::strcspn;
}
extern "C" {
typedef void (*__cppparse_handler)();
__cppparse_handler cppparse_set_terminate(__cppparse_handler f);
__cppparse_handler cppparse_set_unexpected(__cppparse_handler f);
__declspec(noreturn) void cppparse_terminate(void);
__declspec(noreturn) void cppparse_unexpected(void);
int cppparse_uncaught_exception(void);
}

namespace std {

class exception {
public:
exception() {}
exception(const exception&) {}
exception& operator=(const exception&) { return *this; }
virtual ~exception() {}
virtual const char* what() const { return "exception"; }
};

typedef void (*terminate_handler)();
typedef void (*unexpected_handler)();

inline terminate_handler set_terminate(terminate_handler f) { return cppparse_set_terminate(f); }
inline unexpected_handler set_unexpected(unexpected_handler f) { return cppparse_set_unexpected(f); }
__declspec(noreturn) inline void terminate() { cppparse_terminate(); }
__declspec(noreturn) inline void unexpected() { cppparse_unexpected(); }
inline bool uncaught_exception() { return cppparse_uncaught_exception() != 0; }

}
namespace std {

class bad_alloc : public exception {
public:
bad_alloc() {}
virtual ~bad_alloc() {}
virtual const char* what() const { return "bad allocation"; }
};

struct nothrow_t {};
const nothrow_t nothrow = {};

typedef void (*new_handler)();
new_handler set_new_handler(new_handler new_p) throw();

}

void* operator new(size_t) throw(std::bad_alloc);
void* operator new[](size_t) throw(std::bad_alloc);
void operator delete(void*) throw();
void operator delete[](void*) throw();
void* operator new(size_t, const std::nothrow_t&) throw();
void* operator new[](size_t, const std::nothrow_t&) throw();
void operator delete(void*, const std::nothrow_t&) throw();
void operator delete[](void*, const std::nothrow_t&) throw();
inline void* operator new(size_t, void* place) throw() { return place; }
inline void* operator new[](size_t, void* place) throw() { return place; }
inline void operator delete(void*, void*) throw() {}
inline void operator delete[](void*, void*) throw() {}
namespace std {

template <class T>
class allocator {
public:
typedef size_t size_type;
typedef ptrdiff_t difference_type;
typedef T* pointer;
typedef const T* const_pointer;
typedef T& reference;
typedef const T& const_reference;
typedef T value_type;
template <class U> struct rebind { typedef allocator<U> other; };

allocator() {}
allocator(const allocator&) {}
template <class U> allocator(const allocator<U>&) {}
pointer address(reference r) const { return &r; }
const_pointer address(const_reference r) const { return &r; }
pointer allocate(size_type n, const void* = 0) { return static_cast<pointer>(::operator new(n * sizeof(T))); }
void deallocate(pointer p, size_type) { ::operator delete(p); }
size_type max_size() const { return ~static_cast<size_t>(0) / sizeof(T); }
void construct(pointer p, const T& v) { new (p) T(v); }
void destroy(pointer p) { p->~T(); }
};
template <class T, class U> bool operator==(const allocator<T>&, const allocator<U>&) { return true; }
template <class T, class U> bool operator!=(const allocator<T>&, const allocator<U>&) { return false; }

}
typedef char* va_list;






namespace std {
typedef ::va_list va_list;
}
struct _iobuf { void* _Placeholder; };
typedef struct _iobuf FILE;
typedef __cppparse_int64 fpos_t;

extern "C" {
FILE* __acrt_iob_func(unsigned index);
FILE* fopen(const char* name, const char* mode);
int fclose(FILE* f);
int fflush(FILE* f);
size_t fread(void* buffer, size_t size, size_t count, FILE* f);
size_t fwrite(const void* buffer, size_t size, size_t count, FILE* f);
int fseek(FILE* f, long offset, int origin);
long ftell(FILE* f);
int _fseeki64(FILE* f, __cppparse_int64 offset, int origin);
__cppparse_int64 _ftelli64(FILE* f);
int feof(FILE* f);
int ferror(FILE* f);
int fgetc(FILE* f);
char* fgets(char* buffer, int n, FILE* f);
int fputc(int c, FILE* f);
int fputs(const char* s, FILE* f);
int getc(FILE* f);
int putc(int c, FILE* f);
int getchar(void);
int putchar(int c);
int puts(const char* s);
int ungetc(int c, FILE* f);
int printf(const char* format, ...);
int fprintf(FILE* f, const char* format, ...);
int sprintf(char* buffer, const char* format, ...);
int _snprintf(char* buffer, size_t n, const char* format, ...);
int vprintf(const char* format, va_list args);
int vfprintf(FILE* f, const char* format, va_list args);
int vsprintf(char* buffer, const char* format, va_list args);
int sscanf(const char* s, const char* format, ...);
int remove(const char* name);
int rename(const char* from, const char* to);
int setvbuf(FILE* f, char* buffer, int mode, size_t size);
void perror(const char* message);
}














namespace std {
using ::FILE; using ::fpos_t;
using ::fopen; using ::fclose; using ::fflush; using ::fread; using ::fwrite; using ::fseek; using ::ftell; using ::_fseeki64; using ::_ftelli64;
using ::feof; using ::ferror; using ::fgetc; using ::fgets; using ::fputc; using ::fputs; using ::getc; using ::putc;
using ::getchar; using ::putchar; using ::puts; using ::ungetc; using ::printf; using ::fprintf; using ::sprintf;
using ::vprintf; using ::vfprintf; using ::vsprintf;
using ::sscanf; using ::remove; using ::rename; using ::setvbuf; using ::perror;
}
typedef unsigned short wint_t;
typedef int mbstate_t;






extern "C" {
size_t wcslen(const wchar_t* s);
int wcscmp(const wchar_t* a, const wchar_t* b);
int wcsncmp(const wchar_t* a, const wchar_t* b, size_t n);
wchar_t* wcscpy(wchar_t* dst, const wchar_t* src);
wchar_t* wcsncpy(wchar_t* dst, const wchar_t* src, size_t n);
wchar_t* wcscat(wchar_t* dst, const wchar_t* src);
wchar_t* wcsncat(wchar_t* dst, const wchar_t* src, size_t n);
const wchar_t* wcschr(const wchar_t* s, wchar_t c);
const wchar_t* wcsrchr(const wchar_t* s, wchar_t c);
const wchar_t* wcspbrk(const wchar_t* s, const wchar_t* accept);
const wchar_t* wcsstr(const wchar_t* s, const wchar_t* sub);
size_t wcsspn(const wchar_t* s, const wchar_t* accept);
size_t wcscspn(const wchar_t* s, const wchar_t* reject);
long wcstol(const wchar_t* s, wchar_t** end, int base);
unsigned long wcstoul(const wchar_t* s, wchar_t** end, int base);
double wcstod(const wchar_t* s, wchar_t** end);
size_t mbrlen(const char* s, size_t n, mbstate_t* state);
size_t mbrtowc(wchar_t* out, const char* s, size_t n, mbstate_t* state);
size_t wcrtomb(char* out, wchar_t c, mbstate_t* state);
size_t mbstowcs(wchar_t* dst, const char* src, size_t n);
size_t wcstombs(char* dst, const wchar_t* src, size_t n);
int mbtowc(wchar_t* out, const char* s, size_t n);
int wctomb(char* out, wchar_t c);
wint_t btowc(int c);
int wctob(wint_t c);
wint_t fgetwc(FILE* f);
wint_t fputwc(wchar_t c, FILE* f);
wchar_t* fgetws(wchar_t* buf, int n, FILE* f);
int fputws(const wchar_t* s, FILE* f);
wint_t getwc(FILE* f);
wint_t putwc(wchar_t c, FILE* f);
wint_t getwchar(void);
wint_t putwchar(wchar_t c);
wint_t ungetwc(wint_t c, FILE* f);
int wprintf(const wchar_t* format, ...);
int fwprintf(FILE* f, const wchar_t* format, ...);
int wscanf(const wchar_t* format, ...);
int fwscanf(FILE* f, const wchar_t* format, ...);

int _wcscoll_l(const wchar_t* a, const wchar_t* b, _locale_t locale);
size_t _wcsxfrm_l(wchar_t* dst, const wchar_t* src, size_t n, _locale_t locale);



inline wchar_t* wmemcpy(wchar_t* dst, const wchar_t* src, size_t n) { return static_cast<wchar_t*>(memcpy(dst, src, n * sizeof(wchar_t))); }
inline wchar_t* wmemmove(wchar_t* dst, const wchar_t* src, size_t n) { return static_cast<wchar_t*>(memmove(dst, src, n * sizeof(wchar_t))); }
inline wchar_t* wmemset(wchar_t* dst, wchar_t c, size_t n)
{
for (wchar_t* p = dst; n > 0; ++p, --n) *p = c;
return dst;
}
inline int wmemcmp(const wchar_t* a, const wchar_t* b, size_t n)
{
for (; n > 0; ++a, ++b, --n) if (*a != *b) return *a < *b ? -1 : 1;
return 0;
}
inline const wchar_t* wmemchr(const wchar_t* s, wchar_t c, size_t n)
{
for (; n > 0; ++s, --n) if (*s == c) return s;
return 0;
}
}


inline wchar_t* wcschr(wchar_t* s, wchar_t c) { return const_cast<wchar_t*>(wcschr(static_cast<const wchar_t*>(s), c)); }
inline wchar_t* wcsrchr(wchar_t* s, wchar_t c) { return const_cast<wchar_t*>(wcsrchr(static_cast<const wchar_t*>(s), c)); }
inline wchar_t* wcspbrk(wchar_t* s, const wchar_t* accept) { return const_cast<wchar_t*>(wcspbrk(static_cast<const wchar_t*>(s), accept)); }
inline wchar_t* wcsstr(wchar_t* s, const wchar_t* sub) { return const_cast<wchar_t*>(wcsstr(static_cast<const wchar_t*>(s), sub)); }
inline wchar_t* wmemchr(wchar_t* s, wchar_t c, size_t n) { return const_cast<wchar_t*>(wmemchr(static_cast<const wchar_t*>(s), c, n)); }

namespace std {
using ::wint_t; using ::mbstate_t;
using ::wcslen; using ::wcscmp; using ::wcsncmp; using ::wcscpy; using ::wcsncpy; using ::wcscat; using ::wcsncat;
using ::wcschr; using ::wcsrchr; using ::wcspbrk; using ::wcsstr; using ::wcsspn; using ::wcscspn;
using ::wmemcpy; using ::wmemmove; using ::wmemset; using ::wmemcmp; using ::wmemchr;
using ::wcstol; using ::wcstoul; using ::wcstod;
using ::mbrlen; using ::mbrtowc; using ::wcrtomb; using ::mbstowcs; using ::wcstombs; using ::mbtowc; using ::wctomb; using ::btowc; using ::wctob;
using ::fgetwc; using ::fputwc; using ::fgetws; using ::fputws; using ::getwc; using ::putwc; using ::getwchar; using ::putwchar; using ::ungetwc;
using ::wprintf; using ::fwprintf; using ::wscanf; using ::fwscanf;
}
namespace std {

typedef __cppparse_int64 streamoff;
typedef __cppparse_int64 streamsize;



template <class stateT>
class fpos {
public:
fpos(streamoff off = 0) : m_off(off), m_state() {}
operator streamoff() const { return m_off; }
stateT state() const { return m_state; }
void state(stateT s) { m_state = s; }
fpos& operator+=(streamoff off) { m_off += off; return *this; }
fpos& operator-=(streamoff off) { m_off -= off; return *this; }
private:
streamoff m_off;
stateT m_state;
};
typedef fpos<mbstate_t> streampos;
typedef fpos<mbstate_t> wstreampos;


template <class charT> struct char_traits;

template <>
struct char_traits<char> {
typedef char char_type;
typedef int int_type;
typedef streamoff off_type;
typedef streampos pos_type;
typedef mbstate_t state_type;

static void assign(char_type& c1, const char_type& c2) { c1 = c2; }
static bool eq(const char_type& c1, const char_type& c2) { return c1 == c2; }
static bool lt(const char_type& c1, const char_type& c2) { return static_cast<unsigned char>(c1) < static_cast<unsigned char>(c2); }
static int compare(const char_type* s1, const char_type* s2, size_t n) { return n == 0 ? 0 : memcmp(s1, s2, n); }
static size_t length(const char_type* s) { return strlen(s); }
static const char_type* find(const char_type* s, size_t n, const char_type& a) { return n == 0 ? 0 : static_cast<const char_type*>(memchr(s, a, n)); }
static char_type* move(char_type* s1, const char_type* s2, size_t n) { return n == 0 ? s1 : static_cast<char_type*>(memmove(s1, s2, n)); }
static char_type* copy(char_type* s1, const char_type* s2, size_t n) { return n == 0 ? s1 : static_cast<char_type*>(memcpy(s1, s2, n)); }
static char_type* assign(char_type* s, size_t n, char_type a) { return n == 0 ? s : static_cast<char_type*>(memset(s, a, n)); }
static int_type not_eof(const int_type& c) { return c != eof() ? c : 0; }
static char_type to_char_type(const int_type& c) { return static_cast<char_type>(c); }
static int_type to_int_type(const char_type& c) { return static_cast<unsigned char>(c); }
static bool eq_int_type(const int_type& c1, const int_type& c2) { return c1 == c2; }
static int_type eof() { return -1; }
};


template <>
struct char_traits<wchar_t> {
typedef wchar_t char_type;
typedef wint_t int_type;
typedef streamoff off_type;
typedef wstreampos pos_type;
typedef mbstate_t state_type;

static void assign(char_type& c1, const char_type& c2) { c1 = c2; }
static bool eq(const char_type& c1, const char_type& c2) { return c1 == c2; }
static bool lt(const char_type& c1, const char_type& c2) { return c1 < c2; }
static int compare(const char_type* s1, const char_type* s2, size_t n)
{
for (size_t i = 0; i < n; ++i) if (s1[i] != s2[i]) return s1[i] < s2[i] ? -1 : 1;
return 0;
}
static size_t length(const char_type* s) { return wcslen(s); }
static const char_type* find(const char_type* s, size_t n, const char_type& a)
{
for (size_t i = 0; i < n; ++i) if (s[i] == a) return s + i;
return 0;
}
static char_type* move(char_type* s1, const char_type* s2, size_t n) { return n == 0 ? s1 : static_cast<char_type*>(memmove(s1, s2, n * sizeof(char_type))); }
static char_type* copy(char_type* s1, const char_type* s2, size_t n) { return n == 0 ? s1 : static_cast<char_type*>(memcpy(s1, s2, n * sizeof(char_type))); }
static char_type* assign(char_type* s, size_t n, char_type a) { return n == 0 ? s : wmemset(s, a, n); }
static int_type not_eof(const int_type& c) { return c != eof() ? c : 0; }
static char_type to_char_type(const int_type& c) { return static_cast<char_type>(c); }
static int_type to_int_type(const char_type& c) { return static_cast<int_type>(c); }
static bool eq_int_type(const int_type& c1, const int_type& c2) { return c1 == c2; }
static int_type eof() { return static_cast<int_type>(0xffff); }
};



template <class traits> struct __is_char_traits { static const bool value = false; };
template <> struct __is_char_traits<char_traits<char> > { static const bool value = true; };

}
namespace std {

struct __true_type {};
struct __false_type {};

template <class T> struct __is_integer { typedef __false_type type; };
template <> struct __is_integer<bool> { typedef __true_type type; };
template <> struct __is_integer<char> { typedef __true_type type; };
template <> struct __is_integer<signed char> { typedef __true_type type; };
template <> struct __is_integer<unsigned char> { typedef __true_type type; };
template <> struct __is_integer<short> { typedef __true_type type; };
template <> struct __is_integer<unsigned short> { typedef __true_type type; };
template <> struct __is_integer<int> { typedef __true_type type; };
template <> struct __is_integer<unsigned int> { typedef __true_type type; };
template <> struct __is_integer<long> { typedef __true_type type; };
template <> struct __is_integer<unsigned long> { typedef __true_type type; };
template <> struct __is_integer<__cppparse_int64> { typedef __true_type type; };
template <> struct __is_integer<__cppparse_uint64> { typedef __true_type type; };




template <class T> struct __is_bytewise { typedef typename __is_integer<T>::type type; };
template <> struct __is_bytewise<wchar_t> { typedef __true_type type; };
template <> struct __is_bytewise<float> { typedef __true_type type; };
template <> struct __is_bytewise<double> { typedef __true_type type; };
template <> struct __is_bytewise<long double> { typedef __true_type type; };
template <class T> struct __is_bytewise<T*> { typedef __true_type type; };

}
namespace std {

struct input_iterator_tag {};
struct output_iterator_tag {};
struct forward_iterator_tag : public input_iterator_tag {};
struct bidirectional_iterator_tag : public forward_iterator_tag {};
struct random_access_iterator_tag : public bidirectional_iterator_tag {};

template <class Category, class T, class Distance = ptrdiff_t, class Pointer = T*, class Reference = T&>
struct iterator {
typedef Category iterator_category;
typedef T value_type;
typedef Distance difference_type;
typedef Pointer pointer;
typedef Reference reference;
};

template <class It>
struct iterator_traits {
typedef typename It::iterator_category iterator_category;
typedef typename It::value_type value_type;
typedef typename It::difference_type difference_type;
typedef typename It::pointer pointer;
typedef typename It::reference reference;
};

template <class T>
struct iterator_traits<T*> {
typedef random_access_iterator_tag iterator_category;
typedef T value_type;
typedef ptrdiff_t difference_type;
typedef T* pointer;
typedef T& reference;
};

template <class T>
struct iterator_traits<const T*> {
typedef random_access_iterator_tag iterator_category;
typedef T value_type;
typedef ptrdiff_t difference_type;
typedef const T* pointer;
typedef const T& reference;
};


template <class It, class D>
void __advance(It& it, D n, input_iterator_tag) { while (n > 0) { ++it; --n; } }
template <class It, class D>
void __advance(It& it, D n, bidirectional_iterator_tag) { if (n >= 0) { while (n > 0) { ++it; --n; } } else { while (n < 0) { --it; ++n; } } }
template <class It, class D>
void __advance(It& it, D n, random_access_iterator_tag) { it += n; }
template <class It, class D>
void advance(It& it, D n) { __advance(it, n, typename iterator_traits<It>::iterator_category()); }

template <class It>
typename iterator_traits<It>::difference_type __distance(It first, It last, input_iterator_tag)
{
typename iterator_traits<It>::difference_type n = 0;
for (; first != last; ++first) ++n;
return n;
}
template <class It>
typename iterator_traits<It>::difference_type __distance(It first, It last, random_access_iterator_tag) { return last - first; }
template <class It>
typename iterator_traits<It>::difference_type distance(It first, It last) { return __distance(first, last, typename iterator_traits<It>::iterator_category()); }










struct __pointer_range_tag {};

template <class It, class Integer> struct __range_category2 { typedef typename iterator_traits<It>::iterator_category type; };
template <class It> struct __range_category2<It, __true_type> { typedef __true_type type; };
template <class It> struct __range_category { typedef typename __range_category2<It, typename __is_integer<It>::type>::type type; };

template <class It, class T> struct __range_kind { typedef typename __range_category<It>::type type; };
template <class T> struct __range_kind<T*, T> { typedef __pointer_range_tag type; };
template <class T> struct __range_kind<const T*, T> { typedef __pointer_range_tag type; };

template <class It>
class reverse_iterator {
public:
typedef It iterator_type;
typedef typename iterator_traits<It>::iterator_category iterator_category;
typedef typename iterator_traits<It>::value_type value_type;
typedef typename iterator_traits<It>::difference_type difference_type;
typedef typename iterator_traits<It>::pointer pointer;
typedef typename iterator_traits<It>::reference reference;

reverse_iterator() : m_cur() {}
explicit reverse_iterator(It x) : m_cur(x) {}
reverse_iterator(const reverse_iterator& o) : m_cur(o.m_cur) {}
template <class U> reverse_iterator(const reverse_iterator<U>& o) : m_cur(o.base()) {}
It base() const { return m_cur; }
reference operator*() const { It tmp = m_cur; --tmp; return *tmp; }
pointer operator->() const { It tmp = m_cur; --tmp; return &*tmp; }
reverse_iterator& operator++() { --m_cur; return *this; }
reverse_iterator operator++(int) { reverse_iterator t(*this); --m_cur; return t; }
reverse_iterator& operator--() { ++m_cur; return *this; }
reverse_iterator operator--(int) { reverse_iterator t(*this); ++m_cur; return t; }
reverse_iterator operator+(difference_type n) const { return reverse_iterator(m_cur - n); }
reverse_iterator& operator+=(difference_type n) { m_cur -= n; return *this; }
reverse_iterator operator-(difference_type n) const { return reverse_iterator(m_cur + n); }
reverse_iterator& operator-=(difference_type n) { m_cur += n; return *this; }
reference operator[](difference_type n) const { return *(*this + n); }
private:
It m_cur;
};

template <class It> bool operator==(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return a.base() == b.base(); }
template <class It> bool operator!=(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return !(a.base() == b.base()); }
template <class It> bool operator<(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return b.base() < a.base(); }
template <class It> bool operator>(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return b < a; }
template <class It> bool operator<=(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return !(b < a); }
template <class It> bool operator>=(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return !(a < b); }
template <class It> typename reverse_iterator<It>::difference_type operator-(const reverse_iterator<It>& a, const reverse_iterator<It>& b) { return b.base() - a.base(); }
template <class It> reverse_iterator<It> operator+(typename reverse_iterator<It>::difference_type n, const reverse_iterator<It>& a) { return a + n; }

}
namespace std {



void __throw_out_of_range(const char* what);


template <class charT, class traits = char_traits<charT>, class Allocator = allocator<charT> >
class basic_string {
public:
typedef traits traits_type;
typedef typename traits::char_type value_type;
typedef Allocator allocator_type;
typedef size_t size_type;
typedef ptrdiff_t difference_type;
typedef charT& reference;
typedef const charT& const_reference;
typedef charT* pointer;
typedef const charT* const_pointer;
typedef charT* iterator;
typedef const charT* const_iterator;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<const_iterator> const_reverse_iterator;
static const size_type npos = static_cast<size_type>(-1);


basic_string() : m_size(0), m_cap(__local - 1) { m_bx.buf[0] = charT(); }
explicit basic_string(const Allocator&) : m_size(0), m_cap(__local - 1) { m_bx.buf[0] = charT(); }
basic_string(const basic_string& o) { __init(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string(const basic_string& o, size_type pos, size_type n = npos) { __initSub(o, pos, n); }
basic_string(const basic_string& o, size_type pos, size_type n, const Allocator&) { __initSub(o, pos, n); }
basic_string(const charT* s, size_type n) { __init(s, n); }
basic_string(const charT* s, size_type n, const Allocator&) { __init(s, n); }
basic_string(const charT* s) { __init(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string(const charT* s, const Allocator&) { __init(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string(size_type n, charT c) { __initFill(n, c); }
basic_string(size_type n, charT c, const Allocator&) { __initFill(n, c); }

template <class InputIterator> basic_string(InputIterator first, InputIterator last) { __initRange(first, last, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }
template <class InputIterator> basic_string(InputIterator first, InputIterator last, const Allocator&) { __initRange(first, last, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }
~basic_string() { if (m_cap >= __local) __release(m_bx.ptr, m_cap); }

basic_string& operator=(const basic_string& o) { if (this != &o) assign(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); return *this; }
basic_string& operator=(const charT* s) { return assign(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& operator=(charT c) { return assign(&c, 1); }


iterator begin() { return m_cap < __local ? m_bx.buf : m_bx.ptr; }
const_iterator begin() const { return m_cap < __local ? m_bx.buf : m_bx.ptr; }
iterator end() { return (m_cap < __local ? m_bx.buf : m_bx.ptr) + m_size; }
const_iterator end() const { return (m_cap < __local ? m_bx.buf : m_bx.ptr) + m_size; }
reverse_iterator rbegin() { return reverse_iterator(end()); }
const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
reverse_iterator rend() { return reverse_iterator(begin()); }
const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }


size_type size() const { return m_size; }
size_type length() const { return m_size; }
size_type max_size() const { return npos / 2 / sizeof(charT); }
void resize(size_type n, charT c)
{
if (n > m_cap) __grow(n);
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n > m_size) __fill(p + m_size, n - m_size, c);
m_size = n;
p[n] = charT();
}
void resize(size_type n) { resize(n, charT()); }
size_type capacity() const { return m_cap; }
void reserve(size_type n = 0) { if (n > m_cap) __grow(n); }
void clear() { m_size = 0; (m_cap < __local ? m_bx.buf : m_bx.ptr)[0] = charT(); }
bool empty() const { return m_size == 0; }


const_reference operator[](size_type i) const { return (m_cap < __local ? m_bx.buf : m_bx.ptr)[i]; }
reference operator[](size_type i) { return (m_cap < __local ? m_bx.buf : m_bx.ptr)[i]; }
const_reference at(size_type i) const { if (i >= m_size) __throw_out_of_range("invalid string position"); return (m_cap < __local ? m_bx.buf : m_bx.ptr)[i]; }
reference at(size_type i) { if (i >= m_size) __throw_out_of_range("invalid string position"); return (m_cap < __local ? m_bx.buf : m_bx.ptr)[i]; }


basic_string& operator+=(const basic_string& o) { return append(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string& operator+=(const charT* s) { return append(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& operator+=(charT c)
{
const size_type n = m_size;
if (n < m_cap) {
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
p[n] = c;
p[n + 1] = charT();
m_size = n + 1;
} else __appendGrow(&c, 1);
return *this;
}

basic_string& append(const basic_string& o) { return append(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string& append(const basic_string& o, size_type pos, size_type n)
{
if (pos > o.m_size) __throw_out_of_range("invalid string position");
if (n > o.m_size - pos) n = o.m_size - pos;
return append((o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos, n);
}

basic_string& append(const charT* s, size_type n)
{
const size_type size = m_size;
if (n <= m_cap - size) {
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n) memmove(p + size, s, n * sizeof(charT));
p[size + n] = charT();
m_size = size + n;
} else __appendGrow(s, n);
return *this;
}
basic_string& append(const charT* s) { return append(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& append(size_type n, charT c)
{
if (n > m_cap - m_size) __grow(m_size + n);
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
__fill(p + m_size, n, c);
m_size += n;
p[m_size] = charT();
return *this;
}
template <class InputIterator> basic_string& append(InputIterator first, InputIterator last) { return __appendRange(first, last, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }
void push_back(charT c)
{
const size_type n = m_size;
if (n < m_cap) {
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
p[n] = c;
p[n + 1] = charT();
m_size = n + 1;
} else __appendGrow(&c, 1);
}

basic_string& assign(const basic_string& o) { return assign(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string& assign(const basic_string& o, size_type pos, size_type n)
{
if (pos > o.m_size) __throw_out_of_range("invalid string position");
if (n > o.m_size - pos) n = o.m_size - pos;
return assign((o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos, n);
}

basic_string& assign(const charT* s, size_type n)
{
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n <= m_cap) {
if (n) memmove(p, s, n * sizeof(charT));
} else {
const size_type cap = __newCapacity(n);
charT* d = __allocate(cap);
memcpy(d, s, n * sizeof(charT));
if (m_cap >= __local) __release(p, m_cap);
m_bx.ptr = d;
m_cap = cap;
p = d;
}
p[n] = charT();
m_size = n;
return *this;
}
basic_string& assign(const charT* s) { return assign(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& assign(size_type n, charT c) { clear(); return append(n, c); }
template <class InputIterator> basic_string& assign(InputIterator first, InputIterator last) { return __assignRange(first, last, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }

basic_string& insert(size_type pos, const basic_string& o) { return replace(pos, 0, o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string& insert(size_type pos1, const basic_string& o, size_type pos2, size_type n)
{
if (pos2 > o.m_size) __throw_out_of_range("invalid string position");
if (n > o.m_size - pos2) n = o.m_size - pos2;
return replace(pos1, 0, (o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos2, n);
}
basic_string& insert(size_type pos, const charT* s, size_type n) { return replace(pos, 0, s, n); }
basic_string& insert(size_type pos, const charT* s) { return replace(pos, 0, s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& insert(size_type pos, size_type n, charT c) { return replace(pos, 0, n, c); }
iterator insert(iterator p, charT c)
{
size_type pos = static_cast<size_type>(p - begin());
replace(pos, 0, &c, 1);
return begin() + pos;
}
iterator insert(iterator p) { return insert(p, charT()); }
void insert(iterator p, size_type n, charT c) { replace(static_cast<size_type>(p - begin()), 0, n, c); }
template <class InputIterator> void insert(iterator p, InputIterator first, InputIterator last) { __replaceRange(p, p, first, last, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }

basic_string& erase(size_type pos = 0, size_type n = npos)
{
if (pos > m_size) __throw_out_of_range("invalid string position");
if (n > m_size - pos) n = m_size - pos;
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n) memmove(p + pos, p + pos + n, (m_size - pos - n) * sizeof(charT));
m_size -= n;
p[m_size] = charT();
return *this;
}
iterator erase(iterator p) { size_type pos = static_cast<size_type>(p - begin()); erase(pos, 1); return begin() + pos; }
iterator erase(iterator first, iterator last)
{
size_type pos = static_cast<size_type>(first - begin());
erase(pos, static_cast<size_type>(last - first));
return begin() + pos;
}

basic_string& replace(size_type pos, size_type n1, const basic_string& o) { return replace(pos, n1, o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
basic_string& replace(size_type pos1, size_type n1, const basic_string& o, size_type pos2, size_type n2)
{
if (pos2 > o.m_size) __throw_out_of_range("invalid string position");
if (n2 > o.m_size - pos2) n2 = o.m_size - pos2;
return replace(pos1, n1, (o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos2, n2);
}

basic_string& replace(size_type pos, size_type n1, const charT* s, size_type n2)
{
if (pos > m_size) __throw_out_of_range("invalid string position");
if (n1 > m_size - pos) n1 = m_size - pos;
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n2 != 0 && !(s + n2 <= p || s > p + m_size)) {
const basic_string t(s, n2);
return replace(pos, n1, t.data(), n2);
}
const size_type tail = m_size - pos - n1;
const size_type n = m_size - n1 + n2;
if (n > m_cap) {
const size_type cap = __newCapacity(n);
charT* d = __allocate(cap);
memcpy(d, p, pos * sizeof(charT));
memcpy(d + pos, s, n2 * sizeof(charT));
memcpy(d + pos + n2, p + pos + n1, tail * sizeof(charT));
if (m_cap >= __local) __release(p, m_cap);
m_bx.ptr = d;
m_cap = cap;
p = d;
} else {
if (tail) memmove(p + pos + n2, p + pos + n1, tail * sizeof(charT));
if (n2) memcpy(p + pos, s, n2 * sizeof(charT));
}
m_size = n;
p[n] = charT();
return *this;
}
basic_string& replace(size_type pos, size_type n1, const charT* s) { return replace(pos, n1, s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& replace(size_type pos, size_type n1, size_type n2, charT c)
{
if (pos > m_size) __throw_out_of_range("invalid string position");
if (n1 > m_size - pos) n1 = m_size - pos;
const size_type tail = m_size - pos - n1;
const size_type n = m_size - n1 + n2;
if (n > m_cap) __grow(n);
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (tail) memmove(p + pos + n2, p + pos + n1, tail * sizeof(charT));
__fill(p + pos, n2, c);
m_size = n;
p[n] = charT();
return *this;
}
basic_string& replace(iterator i1, iterator i2, const basic_string& o) { return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), o.data(), o.m_size); }
basic_string& replace(iterator i1, iterator i2, const charT* s, size_type n) { return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), s, n); }
basic_string& replace(iterator i1, iterator i2, const charT* s) { return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
basic_string& replace(iterator i1, iterator i2, size_type n, charT c) { return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), n, c); }
template <class InputIterator> basic_string& replace(iterator i1, iterator i2, InputIterator j1, InputIterator j2) { return __replaceRange(i1, i2, j1, j2, static_cast<typename __range_kind<InputIterator, charT>::type*>(0)); }

size_type copy(charT* s, size_type n, size_type pos = 0) const
{
if (pos > m_size) __throw_out_of_range("invalid string position");
if (n > m_size - pos) n = m_size - pos;
if (n) memcpy(s, (m_cap < __local ? m_bx.buf : m_bx.ptr) + pos, n * sizeof(charT));
return n;
}

void swap(basic_string& o)
{
__bx b = m_bx; m_bx = o.m_bx; o.m_bx = b;
size_type s = m_size; m_size = o.m_size; o.m_size = s;
size_type c = m_cap; m_cap = o.m_cap; o.m_cap = c;
}


const charT* c_str() const { return m_cap < __local ? m_bx.buf : m_bx.ptr; }
const charT* data() const { return m_cap < __local ? m_bx.buf : m_bx.ptr; }
allocator_type get_allocator() const { return allocator_type(); }

size_type find(const basic_string& o, size_type pos = 0) const { return find(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }

size_type find(const charT* s, size_type pos, size_type n) const
{
if (pos > m_size || n > m_size - pos) return npos;
if (n == 0) return pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
const charT* const last = p + (m_size - n);
for (const charT* q = p + pos; q <= last; ++q) {
const size_type room = __dist(q, last) + 1;
q = __is_char_traits<traits>::value ? static_cast<const charT*>(memchr(q, s[0], room)) : traits::find(q, room, s[0]);
if (!q) return npos;
if ((__is_char_traits<traits>::value ? memcmp(q + 1, s + 1, n - 1) : traits::compare(q + 1, s + 1, n - 1)) == 0) return __dist(p, q);
}
return npos;
}
size_type find(const charT* s, size_type pos = 0) const { return find(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type find(charT c, size_type pos = 0) const
{
if (pos >= m_size) return npos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
const charT* q = __is_char_traits<traits>::value ? static_cast<const charT*>(memchr(p + pos, c, m_size - pos)) : traits::find(p + pos, m_size - pos, c);
return q ? __dist(p, q) : npos;
}
size_type rfind(const basic_string& o, size_type pos = npos) const { return rfind(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }
size_type rfind(const charT* s, size_type pos, size_type n) const
{
if (n > m_size) return npos;
size_type i = m_size - n;
if (pos < i) i = pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (;; --i) {
if (traits::compare(p + i, s, n) == 0) return i;
if (i == 0) return npos;
}
}
size_type rfind(const charT* s, size_type pos = npos) const { return rfind(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type rfind(charT c, size_type pos = npos) const
{
if (m_size == 0) return npos;
size_type i = m_size - 1;
if (pos < i) i = pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (;; --i) {
if (traits::eq(p[i], c)) return i;
if (i == 0) return npos;
}
}

size_type find_first_of(const basic_string& o, size_type pos = 0) const { return find_first_of(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }
size_type find_first_of(const charT* s, size_type pos, size_type n) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (size_type i = pos; i < m_size; ++i) if (traits::find(s, n, p[i])) return i;
return npos;
}
size_type find_first_of(const charT* s, size_type pos = 0) const { return find_first_of(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type find_first_of(charT c, size_type pos = 0) const { return find(c, pos); }
size_type find_last_of(const basic_string& o, size_type pos = npos) const { return find_last_of(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }
size_type find_last_of(const charT* s, size_type pos, size_type n) const
{
if (m_size == 0) return npos;
size_type i = m_size - 1;
if (pos < i) i = pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (;; --i) {
if (traits::find(s, n, p[i])) return i;
if (i == 0) return npos;
}
}
size_type find_last_of(const charT* s, size_type pos = npos) const { return find_last_of(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type find_last_of(charT c, size_type pos = npos) const { return rfind(c, pos); }
size_type find_first_not_of(const basic_string& o, size_type pos = 0) const { return find_first_not_of(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }
size_type find_first_not_of(const charT* s, size_type pos, size_type n) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (size_type i = pos; i < m_size; ++i) if (!traits::find(s, n, p[i])) return i;
return npos;
}
size_type find_first_not_of(const charT* s, size_type pos = 0) const { return find_first_not_of(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type find_first_not_of(charT c, size_type pos = 0) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (size_type i = pos; i < m_size; ++i) if (!traits::eq(p[i], c)) return i;
return npos;
}
size_type find_last_not_of(const basic_string& o, size_type pos = npos) const { return find_last_not_of(o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, pos, o.m_size); }
size_type find_last_not_of(const charT* s, size_type pos, size_type n) const
{
if (m_size == 0) return npos;
size_type i = m_size - 1;
if (pos < i) i = pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (;; --i) {
if (!traits::find(s, n, p[i])) return i;
if (i == 0) return npos;
}
}
size_type find_last_not_of(const charT* s, size_type pos = npos) const { return find_last_not_of(s, pos, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
size_type find_last_not_of(charT c, size_type pos = npos) const
{
if (m_size == 0) return npos;
size_type i = m_size - 1;
if (pos < i) i = pos;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
for (;; --i) {
if (!traits::eq(p[i], c)) return i;
if (i == 0) return npos;
}
}

basic_string substr(size_type pos = 0, size_type n = npos) const { basic_string r(*this, pos, n); return r; }

int compare(const basic_string& o) const
{
const size_type n = m_size < o.m_size ? m_size : o.m_size;
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
const charT* q = o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr;
const int r = __is_char_traits<traits>::value ? memcmp(p, q, n) : traits::compare(p, q, n);
if (r != 0) return r;
return m_size < o.m_size ? -1 : m_size > o.m_size ? 1 : 0;
}
int compare(size_type pos1, size_type n1, const basic_string& o) const { return compare(pos1, n1, o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr, o.m_size); }
int compare(size_type pos1, size_type n1, const basic_string& o, size_type pos2, size_type n2) const
{
if (pos2 > o.m_size) __throw_out_of_range("invalid string position");
if (n2 > o.m_size - pos2) n2 = o.m_size - pos2;
return compare(pos1, n1, (o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos2, n2);
}
int compare(const charT* s) const { return compare(s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
int compare(size_type pos1, size_type n1, const charT* s) const { return compare(pos1, n1, s, (__is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s))); }
int compare(size_type pos1, size_type n1, const charT* s, size_type n2) const
{
if (pos1 > m_size) __throw_out_of_range("invalid string position");
if (n1 > m_size - pos1) n1 = m_size - pos1;
const int r = traits::compare((m_cap < __local ? m_bx.buf : m_bx.ptr) + pos1, s, n1 < n2 ? n1 : n2);
if (r != 0) return r;
return n1 < n2 ? -1 : n1 > n2 ? 1 : 0;
}

int compare(const charT* s, size_type n) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
const size_type k = m_size < n ? m_size : n;
const int r = __is_char_traits<traits>::value ? memcmp(p, s, k) : traits::compare(p, s, k);
if (r != 0) return r;
return m_size < n ? -1 : m_size > n ? 1 : 0;
}


void __set_size(size_type n) { m_size = n; (m_cap < __local ? m_bx.buf : m_bx.ptr)[n] = charT(); }


bool __equal(const charT* s, size_type n) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
return m_size == n && (__is_char_traits<traits>::value ? memcmp(p, s, n) : traits::compare(p, s, n)) == 0;
}
bool __equal(const charT* s) const
{
const size_type n = __is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s);
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
return m_size == n && (__is_char_traits<traits>::value ? memcmp(p, s, n) : traits::compare(p, s, n)) == 0;
}
bool __equal(const basic_string& o) const
{
const charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
const charT* q = o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr;
return m_size == o.m_size && (__is_char_traits<traits>::value ? memcmp(p, q, m_size) : traits::compare(p, q, m_size)) == 0;
}

private:

static const size_type __local = 16 / sizeof(charT) < 1 ? 1 : 16 / sizeof(charT);
union __bx {
charT buf[16 / sizeof(charT) < 1 ? 1 : 16 / sizeof(charT)];
charT* ptr;
};
__bx m_bx;
size_type m_size;
size_type m_cap;


static size_type __dist(const charT* a, const charT* b)
{
const size_type bytes = reinterpret_cast<size_type>(b) - reinterpret_cast<size_type>(a);
return sizeof(charT) == 1 ? bytes : bytes / sizeof(charT);
}
static charT* __allocate(size_type cap) { Allocator a; return a.allocate(cap + 1); }
static void __release(charT* p, size_type cap) { Allocator a; a.deallocate(p, cap + 1); }
size_type __newCapacity(size_type need) const { size_type cap = m_cap * 2; return cap < need ? need : cap; }
static void __fill(charT* p, size_type n, charT c) { if (n) traits::assign(p, n, c); }
void __init(const charT* s, size_type n)
{
charT* p;
if (n < __local) { m_cap = __local - 1; p = m_bx.buf; }
else { m_cap = n; p = __allocate(n); m_bx.ptr = p; }
if (n) memcpy(p, s, n * sizeof(charT));
p[n] = charT();
m_size = n;
}
void __initFill(size_type n, charT c)
{
charT* p;
if (n < __local) { m_cap = __local - 1; p = m_bx.buf; }
else { m_cap = n; p = __allocate(n); m_bx.ptr = p; }
__fill(p, n, c);
p[n] = charT();
m_size = n;
}
void __initSub(const basic_string& o, size_type pos, size_type n)
{
if (pos > o.m_size) __throw_out_of_range("invalid string position");
if (n > o.m_size - pos) n = o.m_size - pos;
__init((o.m_cap < __local ? o.m_bx.buf : o.m_bx.ptr) + pos, n);
}

void __grow(size_type need)
{
const size_type cap = __newCapacity(need);
charT* d = __allocate(cap);
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
memcpy(d, p, (m_size + 1) * sizeof(charT));
if (m_cap >= __local) __release(p, m_cap);
m_bx.ptr = d;
m_cap = cap;
}

void __appendGrow(const charT* s, size_type n)
{
const size_type size = m_size;
const size_type cap = __newCapacity(size + n);
charT* d = __allocate(cap);
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
memcpy(d, p, size * sizeof(charT));
memcpy(d + size, s, n * sizeof(charT));
d[size + n] = charT();
if (m_cap >= __local) __release(p, m_cap);
m_bx.ptr = d;
m_cap = cap;
m_size = size + n;
}


void __initRange(const charT* first, const charT* last, __pointer_range_tag*) { __init(first, __dist(first, last)); }
template <class N> void __initRange(N n, N c, __true_type*) { __initFill(static_cast<size_type>(n), static_cast<charT>(c)); }
template <class It> void __initRange(It first, It last, forward_iterator_tag*)
{
const size_type n = static_cast<size_type>(std::distance(first, last));
charT* p;
if (n < __local) { m_cap = __local - 1; p = m_bx.buf; }
else { m_cap = n; p = __allocate(n); m_bx.ptr = p; }

try { for (size_type i = 0; i < n; ++i, ++first) p[i] = *first; } catch (...) { if (m_cap >= __local) __release(p, m_cap); throw; }
p[n] = charT();
m_size = n;
}
template <class It> void __initRange(It first, It last, input_iterator_tag*)
{
m_size = 0;
m_cap = __local - 1;
m_bx.buf[0] = charT();
try { for (; first != last; ++first) push_back(*first); } catch (...) { if (m_cap >= __local) __release(m_bx.ptr, m_cap); throw; }
}

basic_string& __appendRange(const charT* first, const charT* last, __pointer_range_tag*) { return append(first, __dist(first, last)); }
template <class N> basic_string& __appendRange(N n, N c, __true_type*) { return append(static_cast<size_type>(n), static_cast<charT>(c)); }


template <class It> basic_string& __appendRange(It first, It last, forward_iterator_tag*)
{
const size_type n = static_cast<size_type>(std::distance(first, last));
const size_type size = m_size;
charT* p = m_cap < __local ? m_bx.buf : m_bx.ptr;
if (n <= m_cap - size) {
try { for (size_type i = 0; i < n; ++i, ++first) p[size + i] = *first; } catch (...) { p[size] = charT(); throw; }
} else {
const size_type cap = __newCapacity(size + n);
charT* d = __allocate(cap);
try { for (size_type i = 0; i < n; ++i, ++first) d[size + i] = *first; } catch (...) { __release(d, cap); throw; }
memcpy(d, p, size * sizeof(charT));
if (m_cap >= __local) __release(p, m_cap);
m_bx.ptr = d;
m_cap = cap;
p = d;
}
p[size + n] = charT();
m_size = size + n;
return *this;
}
template <class It> basic_string& __appendRange(It first, It last, input_iterator_tag*)
{
const basic_string t(first, last);
return append(t.data(), t.m_size);
}

basic_string& __assignRange(const charT* first, const charT* last, __pointer_range_tag*) { return assign(first, __dist(first, last)); }
template <class N> basic_string& __assignRange(N n, N c, __true_type*) { return assign(static_cast<size_type>(n), static_cast<charT>(c)); }


template <class It> basic_string& __assignRange(It first, It last, input_iterator_tag*)
{
basic_string t(first, last);
swap(t);
return *this;
}

basic_string& __replaceRange(iterator i1, iterator i2, const charT* first, const charT* last, __pointer_range_tag*)
{
return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), first, __dist(first, last));
}
template <class N> basic_string& __replaceRange(iterator i1, iterator i2, N n, N c, __true_type*) { return replace(i1, i2, static_cast<size_type>(n), static_cast<charT>(c)); }
template <class It> basic_string& __replaceRange(iterator i1, iterator i2, It first, It last, input_iterator_tag*)
{
const basic_string t(first, last);
return replace(static_cast<size_type>(i1 - begin()), static_cast<size_type>(i2 - i1), t.data(), t.m_size);
}
};

template <class charT, class traits, class Allocator>
const typename basic_string<charT, traits, Allocator>::size_type basic_string<charT, traits, Allocator>::npos;
template <class charT, class traits, class Allocator>
const typename basic_string<charT, traits, Allocator>::size_type basic_string<charT, traits, Allocator>::__local;

typedef basic_string<char> string;
typedef basic_string<wchar_t> wstring;


template <class charT, class traits, class Allocator>
basic_string<charT, traits, Allocator> operator+(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b)
{ basic_string<charT, traits, Allocator> r; r.reserve(a.size() + b.size()); r.append(a.data(), a.size()); r.append(b.data(), b.size()); return r; }
template <class charT, class traits, class Allocator>
basic_string<charT, traits, Allocator> operator+(const charT* a, const basic_string<charT, traits, Allocator>& b)
{
const typename basic_string<charT, traits, Allocator>::size_type n = __is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(a)) : traits::length(a);
basic_string<charT, traits, Allocator> r; r.reserve(n + b.size()); r.append(a, n); r.append(b.data(), b.size()); return r;
}
template <class charT, class traits, class Allocator>
basic_string<charT, traits, Allocator> operator+(charT a, const basic_string<charT, traits, Allocator>& b)
{ basic_string<charT, traits, Allocator> r; r.reserve(1 + b.size()); r.push_back(a); r.append(b.data(), b.size()); return r; }
template <class charT, class traits, class Allocator>
basic_string<charT, traits, Allocator> operator+(const basic_string<charT, traits, Allocator>& a, const charT* b)
{
const typename basic_string<charT, traits, Allocator>::size_type n = __is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(b)) : traits::length(b);
basic_string<charT, traits, Allocator> r; r.reserve(a.size() + n); r.append(a.data(), a.size()); r.append(b, n); return r;
}
template <class charT, class traits, class Allocator>
basic_string<charT, traits, Allocator> operator+(const basic_string<charT, traits, Allocator>& a, charT b)
{ basic_string<charT, traits, Allocator> r; r.reserve(a.size() + 1); r.append(a.data(), a.size()); r.push_back(b); return r; }

template <class charT, class traits, class Allocator>
bool operator==(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return a.__equal(b); }
template <class charT, class traits, class Allocator>
bool operator==(const charT* a, const basic_string<charT, traits, Allocator>& b) { return b.__equal(a); }
template <class charT, class traits, class Allocator>
bool operator==(const basic_string<charT, traits, Allocator>& a, const charT* b) { return a.__equal(b); }
template <class charT, class traits, class Allocator>
bool operator!=(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return !a.__equal(b); }
template <class charT, class traits, class Allocator>
bool operator!=(const charT* a, const basic_string<charT, traits, Allocator>& b) { return !b.__equal(a); }
template <class charT, class traits, class Allocator>
bool operator!=(const basic_string<charT, traits, Allocator>& a, const charT* b) { return !a.__equal(b); }
template <class charT, class traits, class Allocator>
bool operator<(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return a.compare(b) < 0; }
template <class charT, class traits, class Allocator>
bool operator<(const basic_string<charT, traits, Allocator>& a, const charT* b) { return a.compare(b) < 0; }
template <class charT, class traits, class Allocator>
bool operator<(const charT* a, const basic_string<charT, traits, Allocator>& b) { return b.compare(a) > 0; }
template <class charT, class traits, class Allocator>
bool operator>(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return a.compare(b) > 0; }
template <class charT, class traits, class Allocator>
bool operator>(const basic_string<charT, traits, Allocator>& a, const charT* b) { return a.compare(b) > 0; }
template <class charT, class traits, class Allocator>
bool operator>(const charT* a, const basic_string<charT, traits, Allocator>& b) { return b.compare(a) < 0; }
template <class charT, class traits, class Allocator>
bool operator<=(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return a.compare(b) <= 0; }
template <class charT, class traits, class Allocator>
bool operator<=(const basic_string<charT, traits, Allocator>& a, const charT* b) { return a.compare(b) <= 0; }
template <class charT, class traits, class Allocator>
bool operator<=(const charT* a, const basic_string<charT, traits, Allocator>& b) { return b.compare(a) >= 0; }
template <class charT, class traits, class Allocator>
bool operator>=(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) { return a.compare(b) >= 0; }
template <class charT, class traits, class Allocator>
bool operator>=(const basic_string<charT, traits, Allocator>& a, const charT* b) { return a.compare(b) >= 0; }
template <class charT, class traits, class Allocator>
bool operator>=(const charT* a, const basic_string<charT, traits, Allocator>& b) { return b.compare(a) <= 0; }

template <class charT, class traits, class Allocator>
void swap(basic_string<charT, traits, Allocator>& a, basic_string<charT, traits, Allocator>& b) { a.swap(b); }

}
namespace std {




inline char* __message_copy(const char* s)
{
const size_t n = strlen(s);
char* p = static_cast<char*>(malloc(n + 1));
if (p) memcpy(p, s, n + 1);
return p;
}
inline void __message_free(char* p) { free(p); }

class logic_error : public exception {
public:
explicit logic_error(const string& message) : m_what(__message_copy(message.c_str())) {}
explicit logic_error(const char* message) : m_what(__message_copy(message)) {}
logic_error(const logic_error& o) : exception(o), m_what(__message_copy(o.what())) {}
logic_error& operator=(const logic_error& o)
{
if (this != &o) { char* p = __message_copy(o.what()); __message_free(m_what); m_what = p; }
return *this;
}
virtual ~logic_error() { __message_free(m_what); }
virtual const char* what() const { return m_what ? m_what : ""; }
private:
char* m_what;
};

class runtime_error : public exception {
public:
explicit runtime_error(const string& message) : m_what(__message_copy(message.c_str())) {}
explicit runtime_error(const char* message) : m_what(__message_copy(message)) {}
runtime_error(const runtime_error& o) : exception(o), m_what(__message_copy(o.what())) {}
runtime_error& operator=(const runtime_error& o)
{
if (this != &o) { char* p = __message_copy(o.what()); __message_free(m_what); m_what = p; }
return *this;
}
virtual ~runtime_error() { __message_free(m_what); }
virtual const char* what() const { return m_what ? m_what : ""; }
private:
char* m_what;
};

class out_of_range : public logic_error {
public:
explicit out_of_range(const string& message) : logic_error(message) {}
explicit out_of_range(const char* message) : logic_error(message) {}
};

class invalid_argument : public logic_error {
public:
explicit invalid_argument(const string& message) : logic_error(message) {}
explicit invalid_argument(const char* message) : logic_error(message) {}
};

class domain_error : public logic_error {
public:
explicit domain_error(const string& message) : logic_error(message) {}
explicit domain_error(const char* message) : logic_error(message) {}
};

class length_error : public logic_error {
public:
explicit length_error(const string& message) : logic_error(message) {}
explicit length_error(const char* message) : logic_error(message) {}
};

class range_error : public runtime_error {
public:
explicit range_error(const string& message) : runtime_error(message) {}
explicit range_error(const char* message) : runtime_error(message) {}
};

class overflow_error : public runtime_error {
public:
explicit overflow_error(const string& message) : runtime_error(message) {}
explicit overflow_error(const char* message) : runtime_error(message) {}
};

class underflow_error : public runtime_error {
public:
explicit underflow_error(const string& message) : runtime_error(message) {}
explicit underflow_error(const char* message) : runtime_error(message) {}
};


inline void __throw_out_of_range(const char* what) { throw out_of_range(what); }

}
namespace std {

template <class T>
class vector {
public:
typedef T value_type;
typedef size_t size_type;
typedef T* iterator;
typedef const T* const_iterator;
typedef T& reference;
typedef const T& const_reference;
typedef ptrdiff_t difference_type;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<const_iterator> const_reverse_iterator;

vector() : m_data(0), m_size(0), m_cap(0) {}

explicit vector(size_t n) : m_data(0), m_size(0), m_cap(0)
{
try { resize(n); } catch (...) { destroyAll(); ::operator delete(m_data); throw; }
}
vector(size_t n, const T& v) : m_data(0), m_size(0), m_cap(0) { if (n) rebuild(n, 0, n, &v, 0, Bytewise()); }

template <class It> vector(It first, It last) : m_data(0), m_size(0), m_cap(0) { initRange(first, last, static_cast<typename __range_kind<It, T>::type*>(0)); }
vector(const vector& o) : m_data(0), m_size(0), m_cap(0) { if (o.m_size) rebuild(o.m_size, 0, o.m_size, o.m_data, 1, Bytewise()); }
~vector() { destroyAll(); ::operator delete(m_data); }

vector& operator=(const vector& o)
{
if (this != &o) assignRange(o.m_data, o.m_data + o.m_size, static_cast<__pointer_range_tag*>(0));
return *this;
}

size_t size() const { return m_size; }
size_t capacity() const { return m_cap; }
size_t max_size() const { return ~static_cast<size_t>(0) / sizeof(T); }
bool empty() const { return m_size == 0; }
void clear() { destroyAll(); }
void reserve(size_t n) { if (n > m_cap) grow(n); }
void resize(size_t n)
{
if (n > m_cap) grow(n);
while (m_size > n) { --m_size; m_data[m_size].~T(); }
while (m_size < n) { new (m_data + m_size) T(); ++m_size; }
}
void resize(size_t n, const T& v)
{
if (n > m_cap) { rebuild(n, m_size, n - m_size, &v, 0, Bytewise()); return; }
while (m_size > n) { --m_size; m_data[m_size].~T(); }
while (m_size < n) { new (m_data + m_size) T(v); ++m_size; }
}

T& operator[](size_t i) { return m_data[i]; }
const T& operator[](size_t i) const { return m_data[i]; }
T& at(size_t i) { if (i >= m_size) throw out_of_range("invalid vector subscript"); return m_data[i]; }
const T& at(size_t i) const { if (i >= m_size) throw out_of_range("invalid vector subscript"); return m_data[i]; }
T& front() { return m_data[0]; }
const T& front() const { return m_data[0]; }
T& back() { return m_data[m_size - 1]; }
const T& back() const { return m_data[m_size - 1]; }
T* data() { return m_data; }
const T* data() const { return m_data; }
iterator begin() { return m_data; }
reverse_iterator rbegin() { return reverse_iterator(end()); }
reverse_iterator rend() { return reverse_iterator(begin()); }
const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
iterator end() { return m_data + m_size; }
const_iterator begin() const { return m_data; }
const_iterator end() const { return m_data + m_size; }

void push_back(const T& v)
{

if (m_size == m_cap) rebuild(m_cap ? m_cap * 2 : 4, m_size, 1, &v, 0, Bytewise());
else { new (m_data + m_size) T(v); ++m_size; }
}
void pop_back() { --m_size; m_data[m_size].~T(); }

void assign(size_t n, const T& v)
{
destroyAll();
if (n > m_cap) grow(n);
while (m_size < n) { new (m_data + m_size) T(v); ++m_size; }
}
template <class It> void assign(It first, It last) { assignRange(first, last, static_cast<typename __range_kind<It, T>::type*>(0)); }


iterator insert(iterator pos, const T& v)
{
size_t at = static_cast<size_t>(pos - m_data);
if (m_size == m_cap) rebuild(m_cap ? m_cap * 2 : 4, at, 1, &v, 0, Bytewise());
else if (at == m_size) { new (m_data + m_size) T(v); ++m_size; }
else { T copy(v); spread(at, 1, &copy, 0, Bytewise()); }
return m_data + at;
}
void insert(iterator pos, size_t n, const T& v)
{
size_t at = static_cast<size_t>(pos - m_data);
if (n == 0) return;
if (m_size + n > m_cap) rebuild(m_size + n, at, n, &v, 0, Bytewise());
else if (n == 1 && at == m_size) { new (m_data + m_size) T(v); ++m_size; }
else { T copy(v); spread(at, n, &copy, 0, Bytewise()); }
}
template <class It> void insert(iterator pos, It first, It last) { insertRange(pos, first, last, static_cast<typename __range_kind<It, T>::type*>(0)); }
iterator erase(iterator pos) { return erase(pos, pos + 1); }
iterator erase(iterator first, iterator last)
{
size_t at = static_cast<size_t>(first - m_data);
size_t n = static_cast<size_t>(last - first);
if (n != 0) close(at, n, Bytewise());
return m_data + at;
}
void swap(vector& o)
{
T* d = m_data; m_data = o.m_data; o.m_data = d;
size_t s = m_size; m_size = o.m_size; o.m_size = s;
size_t c = m_cap; m_cap = o.m_cap; o.m_cap = c;
}

private:
typedef typename __is_bytewise<T>::type Bytewise;

T* m_data;
size_t m_size;
size_t m_cap;



void initRange(const T* first, const T* last, __pointer_range_tag*)
{
if (first != last) rebuild(static_cast<size_t>(last - first), 0, static_cast<size_t>(last - first), first, 1, Bytewise());
}
template <class N> void initRange(N n, N v, __true_type*)
{
T x = static_cast<T>(v);
if (n) rebuild(static_cast<size_t>(n), 0, static_cast<size_t>(n), &x, 0, Bytewise());
}
template <class It> void initRange(It first, It last, forward_iterator_tag*)
{
size_t n = static_cast<size_t>(std::distance(first, last));
if (n) rebuildRange(n, 0, n, first, Bytewise());
}
template <class It> void initRange(It first, It last, input_iterator_tag*)
{
try { for (; first != last; ++first) push_back(*first); } catch (...) { destroyAll(); ::operator delete(m_data); throw; }
}

void assignRange(const T* first, const T* last, __pointer_range_tag*)
{
size_t n = static_cast<size_t>(last - first);
destroyAll();
if (n > m_cap) grow(n);
while (m_size < n) { new (m_data + m_size) T(first[m_size]); ++m_size; }
}
template <class N> void assignRange(N n, N v, __true_type*) { assign(static_cast<size_t>(n), static_cast<T>(v)); }
template <class It> void assignRange(It first, It last, forward_iterator_tag*)
{
size_t n = static_cast<size_t>(std::distance(first, last));
destroyAll();
if (n > m_cap) grow(n);
for (; first != last; ++first) { new (m_data + m_size) T(*first); ++m_size; }
}
template <class It> void assignRange(It first, It last, input_iterator_tag*)
{
destroyAll();
for (; first != last; ++first) push_back(*first);
}

void insertRange(iterator pos, const T* first, const T* last, __pointer_range_tag*)
{
size_t at = static_cast<size_t>(pos - m_data);
size_t n = static_cast<size_t>(last - first);
if (n == 0) return;
if (m_size + n > m_cap) rebuild(m_size + n, at, n, first, 1, Bytewise());
else if (first >= m_data && first < m_data + m_size) {
vector copy(first, last);
spread(at, n, copy.m_data, 1, Bytewise());
} else spread(at, n, first, 1, Bytewise());
}
template <class N> void insertRange(iterator pos, N n, N v, __true_type*) { insert(pos, static_cast<size_t>(n), static_cast<T>(v)); }
template <class It> void insertRange(iterator pos, It first, It last, forward_iterator_tag*)
{
size_t at = static_cast<size_t>(pos - m_data);
size_t n = static_cast<size_t>(std::distance(first, last));
if (n == 0) return;
if (m_size + n > m_cap) rebuildRange(m_size + n, at, n, first, Bytewise());
else spreadRange(at, n, first, last, Bytewise());
}


template <class It> void insertRange(iterator pos, It first, It last, input_iterator_tag*)
{
size_t at = static_cast<size_t>(pos - m_data);
vector read;
for (; first != last; ++first) read.push_back(*first);
insertRange(m_data + at, read.m_data, read.m_data + read.m_size, static_cast<__pointer_range_tag*>(0));
}

static T* allocate(size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
void grow(size_t n) { rebuild(n, m_size, 0, 0, 0, Bytewise()); }






void rebuild(size_t cap, size_t at, size_t n, const T* src, size_t step, __false_type)
{
T* d = allocate(cap);
size_t k = 0;
try {
for (; k < at; ++k) new (d + k) T(m_data[k]);
for (; k < at + n; ++k, src += step) new (d + k) T(*src);
for (; k < m_size + n; ++k) new (d + k) T(m_data[k - n]);
} catch (...) {
while (k > 0) { --k; d[k].~T(); }
::operator delete(d);
throw;
}
for (k = m_size; k > 0; ) { --k; m_data[k].~T(); }
::operator delete(m_data);
m_data = d;
m_size += n;
m_cap = cap;
}
void rebuild(size_t cap, size_t at, size_t n, const T* src, size_t step, __true_type)
{
T* d = allocate(cap);
if (at) memcpy(d, m_data, at * sizeof(T));
for (size_t i = 0; i < n; ++i, src += step) d[at + i] = *src;
if (at < m_size) memcpy(d + at + n, m_data + at, (m_size - at) * sizeof(T));
::operator delete(m_data);
m_data = d;
m_size += n;
m_cap = cap;
}


void spread(size_t at, size_t n, const T* src, size_t step, __false_type)
{
size_t old = m_size, tail = old - at, i;
if (n > tail) {
for (i = tail; i < n; ++i) { new (m_data + m_size) T(src[i * step]); ++m_size; }
for (i = at; i < old; ++i) { new (m_data + m_size) T(m_data[i]); ++m_size; }
for (i = 0; i < tail; ++i) m_data[at + i] = src[i * step];
} else {
for (i = old - n; i < old; ++i) { new (m_data + m_size) T(m_data[i]); ++m_size; }
for (i = old - n; i > at; --i) m_data[i + n - 1] = m_data[i - 1];
for (i = 0; i < n; ++i) m_data[at + i] = src[i * step];
}
}
void spread(size_t at, size_t n, const T* src, size_t step, __true_type)
{
if (at < m_size) memmove(m_data + at + n, m_data + at, (m_size - at) * sizeof(T));
for (size_t i = 0; i < n; ++i) m_data[at + i] = src[i * step];
m_size += n;
}


template <class It> void rebuildRange(size_t cap, size_t at, size_t n, It first, __false_type)
{
T* d = allocate(cap);
size_t k = 0;
try {
for (; k < at; ++k) new (d + k) T(m_data[k]);
for (; k < at + n; ++k, ++first) new (d + k) T(*first);
for (; k < m_size + n; ++k) new (d + k) T(m_data[k - n]);
} catch (...) {
while (k > 0) { --k; d[k].~T(); }
::operator delete(d);
throw;
}
for (k = m_size; k > 0; ) { --k; m_data[k].~T(); }
::operator delete(m_data);
m_data = d;
m_size += n;
m_cap = cap;
}
template <class It> void rebuildRange(size_t cap, size_t at, size_t n, It first, __true_type)
{
T* d = allocate(cap);
try { for (size_t i = 0; i < n; ++i, ++first) d[at + i] = *first; } catch (...) { ::operator delete(d); throw; }
if (at) memcpy(d, m_data, at * sizeof(T));
if (at < m_size) memcpy(d + at + n, m_data + at, (m_size - at) * sizeof(T));
::operator delete(m_data);
m_data = d;
m_size += n;
m_cap = cap;
}
template <class It> void spreadRange(size_t at, size_t n, It first, It last, __false_type)
{
size_t old = m_size, tail = old - at, i;
if (n > tail) {
It mid = first;
std::advance(mid, static_cast<typename iterator_traits<It>::difference_type>(tail));
for (It s = mid; s != last; ++s) { new (m_data + m_size) T(*s); ++m_size; }
for (i = at; i < old; ++i) { new (m_data + m_size) T(m_data[i]); ++m_size; }
for (i = 0; i < tail; ++i, ++first) m_data[at + i] = *first;
} else {
for (i = old - n; i < old; ++i) { new (m_data + m_size) T(m_data[i]); ++m_size; }
for (i = old - n; i > at; --i) m_data[i + n - 1] = m_data[i - 1];
for (i = 0; i < n; ++i, ++first) m_data[at + i] = *first;
}
}
template <class It> void spreadRange(size_t at, size_t n, It first, It, __true_type)
{
if (at < m_size) memmove(m_data + at + n, m_data + at, (m_size - at) * sizeof(T));
for (size_t i = 0; i < n; ++i, ++first) m_data[at + i] = *first;
m_size += n;
}

void close(size_t at, size_t n, __false_type)
{
for (size_t i = at + n; i < m_size; ++i) m_data[i - n] = m_data[i];
for (; n > 0; --n) { --m_size; m_data[m_size].~T(); }
}
void close(size_t at, size_t n, __true_type)
{
if (at + n < m_size) memmove(m_data + at, m_data + at + n, (m_size - at - n) * sizeof(T));
m_size -= n;
}
void destroyAll()
{
while (m_size > 0) { --m_size; m_data[m_size].~T(); }
}
};

template <class T>
bool operator==(const vector<T>& a, const vector<T>& b)
{
if (a.size() != b.size()) return false;
for (size_t i = 0; i < a.size(); ++i) if (!(a[i] == b[i])) return false;
return true;
}

template <class T>
bool operator!=(const vector<T>& a, const vector<T>& b) { return !(a == b); }

template <class T>
bool operator<(const vector<T>& a, const vector<T>& b)
{
size_t n = a.size() < b.size() ? a.size() : b.size();
for (size_t i = 0; i < n; ++i) {
if (a[i] < b[i]) return true;
if (b[i] < a[i]) return false;
}
return a.size() < b.size();
}

template <class T>
void swap(vector<T>& a, vector<T>& b) { a.swap(b); }

}
namespace cppparse {

enum TokenType { TokEnd, TokIdentifier, TokNumber, TokString, TokChar, TokPunct, TokPreproc };

struct Token {
TokenType type;
std::string text;
int line;
Token() : type(TokEnd), line(0) {}
Token(TokenType t, const std::string& s, int l) : type(t), text(s), line(l) {}
};

class Lexer {
public:
explicit Lexer(const std::string& source);
void run(std::vector<Token>& out);
int lineCount() const { return m_lines; }

private:
void readDirective(std::vector<Token>& out);
void readString(std::vector<Token>& out, char quote, const std::string& prefix);
void readNumber(std::vector<Token>& out);
void readPunct(std::vector<Token>& out);

const std::string& m_src;
size_t m_pos;
int m_line;
int m_lines;
};

}
namespace cppparse {

struct ClassInfo;
struct FunctionInfo;

enum Access { AccessPublic, AccessProtected, AccessPrivate, AccessNone };
const char* accessName(Access a);



struct Directive {
enum Kind { Include, Define, Undef, If, Ifdef, Ifndef, Elif, Else, Endif,
Pragma, Error, Warning, Line, Other };
Kind kind;
int line;
std::string text;
std::string argument;
bool systemInclude;
std::string resolvedPath;
bool isIncludeGuard;
bool inactive;
std::string macroParams;
std::string macroBody;

Directive();
static const char* kindName(Kind k);
};



struct TemplateInfo {
bool isTemplate;
std::vector<std::string> headers;
std::vector<std::string> params;
std::string specializationArgs;

TemplateInfo();
std::string text() const;
};



struct Parameter {
std::string type;
std::string name;
std::string defaultValue;
};

struct LocalVariable {
std::string type;
std::string name;
std::string initializer;
int line;
LocalVariable();
};


struct CallInfo {
enum Kind { Plain, Member, Pointer, Scoped, New, Construct };
Kind kind;
std::string name;
std::string qualifier;
std::string receiver;
int argCount;
int line;
CallInfo();
};


struct BodyNote {
std::string code;
std::string text;
int line;
BodyNote();
};


struct Finding {
enum Severity { Error, Warning, Info };
Severity severity;
std::string code;
std::string file;
int line;
std::string message;
std::string detail;
Finding();
};

struct ExceptionInfo {
int tryBlocks;
int catchHandlers;
int throwStatements;
bool functionTryBlock;
std::vector<std::string> caughtTypes;
ExceptionInfo();
};

struct FunctionInfo {
std::string name;
std::string qualifier;
std::string qualifierText;
std::string scope;
std::string returnType;
std::vector<Parameter> params;
std::string paramText;
bool isConst, isVolatile, isVirtual, isPureVirtual, isStatic, isInline;
bool isExplicit, isExtern, isFriend;
bool isConstructor, isDestructor, isOperator, isConversion;
bool hasBody, hasInitializerList;
std::string initializerList;
std::string exceptionSpec;
std::string attributes;
TemplateInfo tmpl;
Access access;
std::string file;
int line;
int endLine;
std::string condition;
ExceptionInfo exceptions;
std::vector<LocalVariable> locals;
std::vector<std::string> bodyIdents;
std::vector<CallInfo> calls;
std::vector<BodyNote> notes;
std::vector<std::string> localTypedefs;
int returnsValue;
int returnsVoid;
size_t bodyBegin;
size_t bodyEnd;
bool typeChecked;


std::string definedAt;
std::string declaredAt;
FunctionInfo* definition;
ClassInfo* ownerClass;
std::string linkNote;

FunctionInfo();
std::string signature() const;
std::string fullName() const;
std::string displayName() const;
bool isDefinition() const { return hasBody; }
};



struct VariableInfo {
std::string type, name, initializer, bitField;
std::string qualifier;
std::string scope, file, condition;
bool isStatic, isExtern, isMutable, isConst;
Access access;
int line;
std::string definedAt;
VariableInfo();
std::string fullName() const;
};

struct TypedefInfo {
std::string text, name, scope, file, condition;
Access access;
int line;
TypedefInfo();
};

struct EnumInfo {
std::string name, scope, file, condition;
std::vector<std::string> enumerators;
Access access;
int line;
EnumInfo();
};

struct UsingInfo { std::string text, file; int line; UsingInfo(); };
struct FriendInfo { std::string text, file; int line; FriendInfo(); };



struct BaseClass {
std::string name;
Access access;
bool isVirtual;
ClassInfo* resolved;
BaseClass();
};

struct ClassInfo {
enum Kind { Class, Struct, Union };
Kind kind;
std::string name;
std::string qualifiedName;
std::string scope;
std::string attributes;
std::string file, condition;
TemplateInfo tmpl;
std::vector<BaseClass> bases;
std::vector<FunctionInfo> methods;
std::vector<VariableInfo> fields;
std::vector<TypedefInfo> typedefs;
std::vector<EnumInfo> enums;
std::vector<FriendInfo> friends;
std::vector<UsingInfo> usings;
std::vector<ClassInfo*> nested;
ClassInfo* owner;
bool isDefinition;
bool isAbstract;
bool isTypedefName;
Access access;
int line, endLine;


std::vector<ClassInfo*> derived;
std::vector<ClassInfo*> associations;

ClassInfo();
static const char* kindName(Kind k);
std::string displayName() const;
};



struct SourceFile {
std::string path;
std::string origin;
std::string project;
bool isHeader;
int lineCount;
int tokenCount;

std::vector<Directive> directives;
std::string includeGuard;
bool pragmaOnce;

std::vector<ClassInfo*> classes;
std::vector<ClassInfo*> allClasses;
std::vector<FunctionInfo> functions;
std::vector<VariableInfo> variables;
std::vector<TypedefInfo> typedefs;
std::vector<EnumInfo> enums;
std::vector<UsingInfo> usings;
std::vector<std::string> namespaces;
std::vector<std::string> diagnostics;
std::vector<Token> tokens;

SourceFile();
~SourceFile();
private:
SourceFile(const SourceFile&);
SourceFile& operator=(const SourceFile&);
};



struct ProjectInfo {
std::string path;
std::string name;
std::string kind;
std::string version;
std::string toolset;
std::vector<std::string> configurations;
std::vector<std::string> headerFiles;
std::vector<std::string> sourceFiles;
std::vector<std::string> otherFiles;
std::vector<std::string> includeDirs;
std::vector<std::string> preprocessorDefinitions;
std::vector<std::string> warnings;
};

struct SolutionInfo {
std::string path;
std::string version;
std::vector<std::string> projectPaths;
std::vector<std::string> warnings;
};

}
namespace std {

template <class T>
void swap(T& a, T& b)
{
T t(a);
a = b;
b = t;
}

template <class A, class B>
struct pair {
typedef A first_type;
typedef B second_type;
A first;
B second;
pair() : first(), second() {}
pair(const A& a, const B& b) : first(a), second(b) {}
pair(const pair& o) : first(o.first), second(o.second) {}
template <class U, class W> pair(const pair<U, W>& o) : first(o.first), second(o.second) {}
pair& operator=(const pair& o) { first = o.first; second = o.second; return *this; }
};

template <class A, class B>
pair<A, B> make_pair(A a, B b)
{
return pair<A, B>(a, b);
}

template <class A, class B>
bool operator==(const pair<A, B>& x, const pair<A, B>& y)
{
return x.first == y.first && x.second == y.second;
}

template <class A, class B>
bool operator!=(const pair<A, B>& x, const pair<A, B>& y)
{
return !(x == y);
}

template <class A, class B>
bool operator<(const pair<A, B>& x, const pair<A, B>& y)
{
if (x.first < y.first) return true;
if (y.first < x.first) return false;
return x.second < y.second;
}

}
namespace std {

template <class Key, class Value, class KeyOf, class Cmp>
class __tree {
public:
struct node {
Value value;
node* left;
node* right;
node* parent;
int height;
node(const Value& v) : value(v), left(0), right(0), parent(0), height(1) {}
};

class iterator {
public:
typedef bidirectional_iterator_tag iterator_category;
typedef Value value_type;
typedef ptrdiff_t difference_type;
typedef Value* pointer;
typedef Value& reference;
iterator() : n(0), owner(0) {}
iterator(node* at, const __tree* t) : n(at), owner(t) {}
Value& operator*() const { return n->value; }
Value* operator->() const { return &n->value; }
bool operator==(const iterator& o) const { return n == o.n; }
bool operator!=(const iterator& o) const { return n != o.n; }
iterator& operator++() { n = __tree::next(n); return *this; }
iterator operator++(int) { iterator t(*this); n = __tree::next(n); return t; }
iterator& operator--() { n = n ? __tree::prev(n) : __tree::rightmost(owner->m_root); return *this; }
iterator operator--(int) { iterator t(*this); --*this; return t; }
node* n;
const __tree* owner;
};
typedef iterator const_iterator;

__tree() : m_root(0), m_size(0) {}
__tree(const __tree& o) : m_root(0), m_size(0) { copyFrom(o); }
~__tree() { clear(); }
__tree& operator=(const __tree& o) { if (this != &o) { clear(); copyFrom(o); } return *this; }

size_t size() const { return m_size; }
bool empty() const { return m_size == 0; }
void clear() { destroy(m_root); m_root = 0; m_size = 0; }
iterator begin() const { return iterator(leftmost(m_root), this); }
iterator end() const { return iterator(0, this); }
void swap(__tree& o) { node* r = m_root; m_root = o.m_root; o.m_root = r; size_t s = m_size; m_size = o.m_size; o.m_size = s; }

iterator find(const Key& k) const
{
node* n = lowerNode(k);
if (n && !m_cmp(k, m_keyOf(n->value))) return iterator(n, this);
return end();
}
size_t count(const Key& k) const { return find(k) == end() ? 0 : 1; }
iterator lower_bound(const Key& k) const { return iterator(lowerNode(k), this); }
iterator upper_bound(const Key& k) const
{
node* best = 0;
for (node* n = m_root; n;) {
if (m_cmp(k, m_keyOf(n->value))) { best = n; n = n->left; } else n = n->right;
}
return iterator(best, this);
}

pair<iterator, bool> insert(const Value& v)
{
const Key& k = m_keyOf(v);
node* parent = 0;
node** link = &m_root;
while (*link) {
parent = *link;
if (m_cmp(k, m_keyOf(parent->value))) link = &parent->left;
else if (m_cmp(m_keyOf(parent->value), k)) link = &parent->right;
else return pair<iterator, bool>(iterator(parent, this), false);
}
node* n = static_cast<node*>(::operator new(sizeof(node)));
new (n) node(v);
n->parent = parent;
*link = n;
++m_size;
rebalance(parent);
return pair<iterator, bool>(iterator(n, this), true);
}


iterator insertEqual(const Value& v)
{
const Key& k = m_keyOf(v);
node* parent = 0;
node** link = &m_root;
while (*link) {
parent = *link;
link = m_cmp(k, m_keyOf(parent->value)) ? &parent->left : &parent->right;
}
node* n = static_cast<node*>(::operator new(sizeof(node)));
try { new (n) node(v); } catch (...) { ::operator delete(n); throw; }
n->parent = parent;
*link = n;
++m_size;
rebalance(parent);
return iterator(n, this);
}
size_t countEqual(const Key& k) const
{
size_t c = 0;
for (iterator i = lower_bound(k), e = upper_bound(k); i != e; ++i) ++c;
return c;
}
size_t eraseEqual(const Key& k)
{
size_t c = 0;
for (iterator i = lower_bound(k), e = upper_bound(k); i != e; ++c) { iterator n = i; ++n; erase(i); i = n; }
return c;
}

void erase(iterator at)
{
node* z = at.n;
if (!z) return;
unlink(z);
z->~node();
::operator delete(z);
--m_size;
}
size_t erase(const Key& k)
{
iterator it = find(k);
if (it == end()) return 0;
erase(it);
return 1;
}
void erase(iterator first, iterator last)
{
while (first != last) { iterator n = first; ++n; erase(first); first = n; }
}

static node* leftmost(node* n) { if (n) while (n->left) n = n->left; return n; }
static node* rightmost(node* n) { if (n) while (n->right) n = n->right; return n; }
static node* next(node* n)
{
if (n->right) return leftmost(n->right);
while (n->parent && n->parent->right == n) n = n->parent;
return n->parent;
}
static node* prev(node* n)
{
if (n->left) return rightmost(n->left);
while (n->parent && n->parent->left == n) n = n->parent;
return n->parent;
}

private:
node* m_root;
size_t m_size;
Cmp m_cmp;
KeyOf m_keyOf;

node* lowerNode(const Key& k) const
{
node* best = 0;
for (node* n = m_root; n;) {
if (m_cmp(m_keyOf(n->value), k)) n = n->right;
else { best = n; n = n->left; }
}
return best;
}
void copyFrom(const __tree& o)
{
for (node* n = leftmost(o.m_root); n; n = next(n)) insertEqual(n->value);
}
void destroy(node* n)
{
if (!n) return;
destroy(n->left);
destroy(n->right);
n->~node();
::operator delete(n);
}
static int heightOf(node* n) { return n ? n->height : 0; }
static int balance(node* n) { return heightOf(n->left) - heightOf(n->right); }
static void update(node* n)
{
int l = heightOf(n->left), r = heightOf(n->right);
n->height = (l > r ? l : r) + 1;
}
void replaceChild(node* parent, node* old, node* with)
{
if (!parent) m_root = with;
else if (parent->left == old) parent->left = with;
else parent->right = with;
}
node* rotateLeft(node* x)
{
node* y = x->right;
x->right = y->left;
if (y->left) y->left->parent = x;
y->parent = x->parent;
replaceChild(x->parent, x, y);
y->left = x;
x->parent = y;
update(x);
update(y);
return y;
}
node* rotateRight(node* x)
{
node* y = x->left;
x->left = y->right;
if (y->right) y->right->parent = x;
y->parent = x->parent;
replaceChild(x->parent, x, y);
y->right = x;
x->parent = y;
update(x);
update(y);
return y;
}
void rebalance(node* n)
{
while (n) {
update(n);
node* up = n->parent;
int b = balance(n);
if (b > 1) { if (balance(n->left) < 0) rotateLeft(n->left); rotateRight(n); }
else if (b < -1) { if (balance(n->right) > 0) rotateRight(n->right); rotateLeft(n); }
n = up;
}
}
void unlink(node* z)
{
node* fixFrom;
if (!z->left || !z->right) {
node* c = z->left ? z->left : z->right;
replaceChild(z->parent, z, c);
if (c) c->parent = z->parent;
fixFrom = z->parent;
} else {
node* s = leftmost(z->right);
if (s->parent != z) {
fixFrom = s->parent;
replaceChild(s->parent, s, s->right);
if (s->right) s->right->parent = s->parent;
s->right = z->right;
s->right->parent = s;
} else fixFrom = s;
replaceChild(z->parent, z, s);
s->parent = z->parent;
s->left = z->left;
s->left->parent = s;
}
rebalance(fixFrom);
}
};

}
namespace std {

template <class A, class R> struct unary_function { typedef A argument_type; typedef R result_type; };
template <class A, class B, class R> struct binary_function { typedef A first_argument_type; typedef B second_argument_type; typedef R result_type; };

template <class T> struct plus : public binary_function<T, T, T> { T operator()(const T& a, const T& b) const { return a + b; } };
template <class T> struct minus : public binary_function<T, T, T> { T operator()(const T& a, const T& b) const { return a - b; } };
template <class T> struct multiplies : public binary_function<T, T, T> { T operator()(const T& a, const T& b) const { return a * b; } };
template <class T> struct divides : public binary_function<T, T, T> { T operator()(const T& a, const T& b) const { return a / b; } };
template <class T> struct modulus : public binary_function<T, T, T> { T operator()(const T& a, const T& b) const { return a % b; } };
template <class T> struct negate : public unary_function<T, T> { T operator()(const T& a) const { return -a; } };

template <class T> struct equal_to : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return a == b; } };
template <class T> struct not_equal_to : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return a != b; } };
template <class T> struct greater : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return b < a; } };
template <class T> struct less : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return a < b; } };
template <class T> struct greater_equal : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return !(a < b); } };
template <class T> struct less_equal : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return !(b < a); } };

template <class T> struct logical_and : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return a && b; } };
template <class T> struct logical_or : public binary_function<T, T, bool> { bool operator()(const T& a, const T& b) const { return a || b; } };
template <class T> struct logical_not : public unary_function<T, bool> { bool operator()(const T& a) const { return !a; } };

template <class P>
class unary_negate : public unary_function<typename P::argument_type, bool> {
public:
explicit unary_negate(const P& p) : m_p(p) {}
bool operator()(const typename P::argument_type& a) const { return !m_p(a); }
private:
P m_p;
};
template <class P> unary_negate<P> not1(const P& p) { return unary_negate<P>(p); }

template <class P>
class binary_negate : public binary_function<typename P::first_argument_type, typename P::second_argument_type, bool> {
public:
explicit binary_negate(const P& p) : m_p(p) {}
bool operator()(const typename P::first_argument_type& a, const typename P::second_argument_type& b) const { return !m_p(a, b); }
private:
P m_p;
};
template <class P> binary_negate<P> not2(const P& p) { return binary_negate<P>(p); }

template <class F>
class binder1st : public unary_function<typename F::second_argument_type, typename F::result_type> {
public:
binder1st(const F& f, const typename F::first_argument_type& a) : m_f(f), m_a(a) {}
typename F::result_type operator()(const typename F::second_argument_type& b) const { return m_f(m_a, b); }
typename F::result_type operator()(typename F::second_argument_type& b) const { return m_f(m_a, b); }
private:
F m_f;
typename F::first_argument_type m_a;
};
template <class F, class A> binder1st<F> bind1st(const F& f, const A& a) { return binder1st<F>(f, typename F::first_argument_type(a)); }

template <class F>
class binder2nd : public unary_function<typename F::first_argument_type, typename F::result_type> {
public:
binder2nd(const F& f, const typename F::second_argument_type& b) : m_f(f), m_b(b) {}
typename F::result_type operator()(const typename F::first_argument_type& a) const { return m_f(a, m_b); }
typename F::result_type operator()(typename F::first_argument_type& a) const { return m_f(a, m_b); }
private:
F m_f;
typename F::second_argument_type m_b;
};
template <class F, class B> binder2nd<F> bind2nd(const F& f, const B& b) { return binder2nd<F>(f, typename F::second_argument_type(b)); }

template <class A, class R>
class pointer_to_unary_function : public unary_function<A, R> {
public:
explicit pointer_to_unary_function(R (*f)(A)) : m_f(f) {}
R operator()(A a) const { return m_f(a); }
private:
R (*m_f)(A);
};
template <class A, class B, class R>
class pointer_to_binary_function : public binary_function<A, B, R> {
public:
explicit pointer_to_binary_function(R (*f)(A, B)) : m_f(f) {}
R operator()(A a, B b) const { return m_f(a, b); }
private:
R (*m_f)(A, B);
};
template <class A, class R> pointer_to_unary_function<A, R> ptr_fun(R (*f)(A)) { return pointer_to_unary_function<A, R>(f); }
template <class A, class B, class R> pointer_to_binary_function<A, B, R> ptr_fun(R (*f)(A, B)) { return pointer_to_binary_function<A, B, R>(f); }

template <class R, class T>
class mem_fun_t : public unary_function<T*, R> {
public:
explicit mem_fun_t(R (T::*m)()) : m_m(m) {}
R operator()(T* p) const { return (p->*m_m)(); }
private:
R (T::*m_m)();
};
template <class R, class T, class A>
class mem_fun1_t : public binary_function<T*, A, R> {
public:
explicit mem_fun1_t(R (T::*m)(A)) : m_m(m) {}
R operator()(T* p, A a) const { return (p->*m_m)(a); }
private:
R (T::*m_m)(A);
};
template <class R, class T>
class const_mem_fun_t : public unary_function<const T*, R> {
public:
explicit const_mem_fun_t(R (T::*m)() const) : m_m(m) {}
R operator()(const T* p) const { return (p->*m_m)(); }
private:
R (T::*m_m)() const;
};
template <class R, class T, class A>
class const_mem_fun1_t : public binary_function<const T*, A, R> {
public:
explicit const_mem_fun1_t(R (T::*m)(A) const) : m_m(m) {}
R operator()(const T* p, A a) const { return (p->*m_m)(a); }
private:
R (T::*m_m)(A) const;
};
template <class R, class T> mem_fun_t<R, T> mem_fun(R (T::*m)()) { return mem_fun_t<R, T>(m); }
template <class R, class T, class A> mem_fun1_t<R, T, A> mem_fun(R (T::*m)(A)) { return mem_fun1_t<R, T, A>(m); }
template <class R, class T> const_mem_fun_t<R, T> mem_fun(R (T::*m)() const) { return const_mem_fun_t<R, T>(m); }
template <class R, class T, class A> const_mem_fun1_t<R, T, A> mem_fun(R (T::*m)(A) const) { return const_mem_fun1_t<R, T, A>(m); }

template <class R, class T>
class mem_fun_ref_t : public unary_function<T, R> {
public:
explicit mem_fun_ref_t(R (T::*m)()) : m_m(m) {}
R operator()(T& r) const { return (r.*m_m)(); }
private:
R (T::*m_m)();
};
template <class R, class T, class A>
class mem_fun1_ref_t : public binary_function<T, A, R> {
public:
explicit mem_fun1_ref_t(R (T::*m)(A)) : m_m(m) {}
R operator()(T& r, A a) const { return (r.*m_m)(a); }
private:
R (T::*m_m)(A);
};
template <class R, class T>
class const_mem_fun_ref_t : public unary_function<T, R> {
public:
explicit const_mem_fun_ref_t(R (T::*m)() const) : m_m(m) {}
R operator()(const T& r) const { return (r.*m_m)(); }
private:
R (T::*m_m)() const;
};
template <class R, class T, class A>
class const_mem_fun1_ref_t : public binary_function<T, A, R> {
public:
explicit const_mem_fun1_ref_t(R (T::*m)(A) const) : m_m(m) {}
R operator()(const T& r, A a) const { return (r.*m_m)(a); }
private:
R (T::*m_m)(A) const;
};
template <class R, class T> mem_fun_ref_t<R, T> mem_fun_ref(R (T::*m)()) { return mem_fun_ref_t<R, T>(m); }
template <class R, class T, class A> mem_fun1_ref_t<R, T, A> mem_fun_ref(R (T::*m)(A)) { return mem_fun1_ref_t<R, T, A>(m); }
template <class R, class T> const_mem_fun_ref_t<R, T> mem_fun_ref(R (T::*m)() const) { return const_mem_fun_ref_t<R, T>(m); }
template <class R, class T, class A> const_mem_fun1_ref_t<R, T, A> mem_fun_ref(R (T::*m)(A) const) { return const_mem_fun1_ref_t<R, T, A>(m); }

}
struct lconv {
char* decimal_point;
char* thousands_sep;
char* grouping;
char* int_curr_symbol;
char* currency_symbol;
char* mon_decimal_point;
char* mon_thousands_sep;
char* mon_grouping;
char* positive_sign;
char* negative_sign;
char int_frac_digits;
char frac_digits;
char p_cs_precedes;
char p_sep_by_space;
char n_cs_precedes;
char n_sep_by_space;
char p_sign_posn;
char n_sign_posn;
wchar_t* _W_decimal_point;
wchar_t* _W_thousands_sep;
wchar_t* _W_int_curr_symbol;
wchar_t* _W_currency_symbol;
wchar_t* _W_mon_decimal_point;
wchar_t* _W_mon_thousands_sep;
wchar_t* _W_positive_sign;
wchar_t* _W_negative_sign;
};

extern "C" {
char* setlocale(int category, const char* locale);
lconv* localeconv(void);



_locale_t _create_locale(int category, const char* locale);
_locale_t _get_current_locale(void);
void _free_locale(_locale_t locale);
int _configthreadlocale(int setting);
}











namespace std {
using ::lconv; using ::setlocale; using ::localeconv;
}
typedef unsigned short wctype_t;

extern "C" {
int iswalnum(wint_t c);
int iswalpha(wint_t c);
int iswcntrl(wint_t c);
int iswdigit(wint_t c);
int iswgraph(wint_t c);
int iswlower(wint_t c);
int iswprint(wint_t c);
int iswpunct(wint_t c);
int iswspace(wint_t c);
int iswupper(wint_t c);
int iswxdigit(wint_t c);
wint_t towlower(wint_t c);
wint_t towupper(wint_t c);
wctype_t wctype(const char* name);
int iswctype(wint_t c, wctype_t type);

int _iswctype_l(wint_t c, wctype_t type, _locale_t locale);
wint_t _towupper_l(wint_t c, _locale_t locale);
wint_t _towlower_l(wint_t c, _locale_t locale);
}

namespace std {
using ::wctype_t;
using ::iswalnum; using ::iswalpha; using ::iswcntrl; using ::iswdigit; using ::iswgraph; using ::iswlower; using ::iswprint;
using ::iswpunct; using ::iswspace; using ::iswupper; using ::iswxdigit; using ::towlower; using ::towupper; using ::wctype; using ::iswctype;
}
struct __std_type_info_data {
const char* _UndecoratedName;
char _DecoratedName[1];
};
struct __type_info_node;
extern "C" int __std_type_info_compare(const __std_type_info_data* a, const __std_type_info_data* b);
extern "C" const char* __std_type_info_name(__std_type_info_data* data, __type_info_node* root);
extern __type_info_node __type_info_root_node;

namespace std {

class type_info {
public:
const char* name() const { return __std_type_info_name(&_Data, &__type_info_root_node); }
const char* raw_name() const { return _Data._DecoratedName; }
bool operator==(const type_info& o) const { return __std_type_info_compare(&_Data, &o._Data) == 0; }
bool operator!=(const type_info& o) const { return __std_type_info_compare(&_Data, &o._Data) != 0; }
bool before(const type_info& o) const { return __std_type_info_compare(&_Data, &o._Data) < 0; }
private:
type_info(const type_info&);
type_info& operator=(const type_info&);
void* _Vfptr;
mutable __std_type_info_data _Data;
};

class bad_cast : public exception {
public:
bad_cast() {}
virtual ~bad_cast() {}
virtual const char* what() const { return "Bad dynamic_cast!"; }
};

class bad_typeid : public exception {
public:
bad_typeid() {}
virtual ~bad_typeid() {}
virtual const char* what() const { return "Attempted a typeid of nullptr pointer!"; }
};


inline void __cppparse_throw_bad_cast() { throw bad_cast(); }
inline void __cppparse_throw_bad_typeid() { throw bad_typeid(); }

}
extern "C" {
long cppparse_interlocked_increment(long volatile* value);
long cppparse_interlocked_decrement(long volatile* value);
long cppparse_interlocked_compare_exchange(long volatile* value, long exchange, long comparand);
}

namespace std {

template <class Facet> struct __default_facet;

class locale {
public:


class facet {
protected:
explicit facet(size_t refs = 0) : m_refs(refs), m_holders(0) {}
virtual ~facet() {}
private:
facet(const facet&);
void operator=(const facet&);
friend class locale;
size_t m_refs;
long volatile m_holders;
};


class id {
public:
size_t __index()
{
long i = m_index;
if (i == 0) {
const long mine = cppparse_interlocked_increment(&__count());
i = cppparse_interlocked_compare_exchange(&m_index, mine, 0);
if (i == 0) i = mine;
}
return static_cast<size_t>(i);
}
private:
long volatile m_index;
static long volatile& __count() { static long volatile n = 0; return n; }
};

typedef int category;
static const category none = 0, collate = 1, ctype = 2, monetary = 4, numeric = 8, time = 16, messages = 32,
all = collate | ctype | monetary | numeric | time | messages;

locale() throw() : m_imp(__global_imp()) { cppparse_interlocked_increment(&m_imp->refs); }
locale(const locale& o) throw() : m_imp(o.m_imp) { cppparse_interlocked_increment(&m_imp->refs); }
explicit locale(const char* name);

locale(const locale& other, const char* name, category cats);
locale(const locale& other, const locale& one, category cats);
template <class Facet> locale(const locale& other, Facet* f) : m_imp(__copy(other.m_imp))
{
if (f) __install(m_imp, f, Facet::id.__index());
m_imp->name = "*";
}
~locale() throw() { __release(m_imp); }
const locale& operator=(const locale& o) throw()
{
cppparse_interlocked_increment(&o.m_imp->refs);
__release(m_imp);
m_imp = o.m_imp;
return *this;
}
template <class Facet> locale combine(const locale& other) const
{
const facet* f = other.__facet(Facet::id.__index());
if (!f) f = __default_facet<Facet>::get();
if (!f) throw runtime_error("locale::combine: the other locale lacks the facet");
locale r(__copy(m_imp));
__install(r.m_imp, const_cast<facet*>(f), Facet::id.__index());
r.m_imp->name = "*";
return r;
}
string name() const { return m_imp->name; }
bool operator==(const locale& o) const { return m_imp == o.m_imp || (m_imp->name != "*" && m_imp->name == o.m_imp->name); }
bool operator!=(const locale& o) const { return !(*this == o); }
template <class charT, class traits, class Allocator>
bool operator()(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) const;


bool operator()(const string& a, const string& b) const;
bool operator()(const wstring& a, const wstring& b) const;
static locale global(const locale& loc);
static const locale& classic();


const facet* __facet(size_t index) const { return index < __slots ? m_imp->facets[index] : 0; }

bool __classic() const { return m_imp == __classic_imp(); }

private:
enum { __slots = 64 };


struct __imp {
long volatile refs;
facet* facets[__slots];
string name;
};
__imp* m_imp;

explicit locale(__imp* imp) : m_imp(imp) {}
static __imp* __new_imp(const char* name)
{
__imp* p = new __imp;
p->refs = 1;
for (int i = 0; i < __slots; ++i) p->facets[i] = 0;
p->name = name;
return p;
}
static __imp* __copy(const __imp* from)
{
__imp* p = __new_imp(from->name.c_str());
for (int i = 0; i < __slots; ++i) { p->facets[i] = from->facets[i]; if (p->facets[i]) cppparse_interlocked_increment(&p->facets[i]->m_holders); }
return p;
}
static void __install(__imp* p, facet* f, size_t index)
{
if (index >= __slots) throw runtime_error("locale: too many facet classes");
cppparse_interlocked_increment(&f->m_holders);
facet* old = p->facets[index];
p->facets[index] = f;
if (old) __drop(old);
}
static void __drop(facet* f) { if (cppparse_interlocked_decrement(&f->m_holders) == 0 && f->m_refs == 0) delete f; }
static void __release(__imp* p)
{
if (cppparse_interlocked_decrement(&p->refs) != 0) return;
for (int i = 0; i < __slots; ++i) if (p->facets[i]) __drop(p->facets[i]);
delete p;
}
static __imp* __classic_imp();
static __imp* __make_classic();
static __imp* __classic_ref() { __imp* c = __classic_imp(); cppparse_interlocked_increment(&c->refs); return c; }

static __imp*& __global_imp() { static __imp* g = __classic_ref(); return g; }
static __imp* __global() { return __global_imp(); }


static __imp* __named_imp(const char* name);
static void __take(__imp* to, const __imp* from, category cats);
static string __combined_name(const __imp* other, const __imp* one, category cats);

static void __carry(__imp* to, const __imp* from, size_t index)
{
if (index >= __slots) return;
facet* f = from->facets[index];
if (f) cppparse_interlocked_increment(&f->m_holders);
facet* old = to->facets[index];
to->facets[index] = f;
if (old) __drop(old);
}
};





inline long volatile& __c_locale_given()
{
static long volatile given = 0;
return given;
}



inline _locale_t __c_locale()
{
if (!__c_locale_given()) return 0;
static const _locale_t c = _create_locale(0, "C");
return c;
}



template <class Facet> struct __default_facet { static const locale::facet* get() { return 0; } };

template <class Facet> const Facet& use_facet(const locale& loc)
{
const locale::facet* f = loc.__facet(Facet::id.__index());
if (!f) f = __default_facet<Facet>::get();
if (!f) throw bad_cast();
return static_cast<const Facet&>(*f);
}

template <class Facet> bool has_facet(const locale& loc) throw() { return loc.__facet(Facet::id.__index()) != 0 || __default_facet<Facet>::get() != 0; }



struct ctype_base {
typedef short mask;
static const mask upper = 0x1, lower = 0x2, digit = 0x4, space = 0x8, punct = 0x10, cntrl = 0x20, xdigit = 0x80,
alpha = 0x100 | 0x1 | 0x2, alnum = alpha | digit, graph = alnum | punct, print = graph | 0x40;

static mask __classify(int c)
{
if (c < 0 || c > 127) return 0;
if (c < 32 || c == 127) return static_cast<mask>((c >= 9 && c <= 13) ? cntrl | space : cntrl);
if (c == 32) return static_cast<mask>(space | 0x40);
if (c >= '0' && c <= '9') return static_cast<mask>(digit | xdigit | 0x40);
if (c >= 'A' && c <= 'Z') return static_cast<mask>(c <= 'F' ? upper | xdigit | 0x140 : upper | 0x140);
if (c >= 'a' && c <= 'z') return static_cast<mask>(c <= 'f' ? lower | xdigit | 0x140 : lower | 0x140);
return static_cast<mask>(punct | 0x40);
}
static mask __wclassify(wint_t c)
{
mask m = 0;
if (iswupper(c)) m |= upper;
if (iswlower(c)) m |= lower;
if (iswdigit(c)) m |= digit;
if (iswspace(c)) m |= space;
if (iswpunct(c)) m |= punct;
if (iswcntrl(c)) m |= cntrl;
if (iswxdigit(c)) m |= xdigit;
if (iswalpha(c)) m |= 0x100;
if (iswprint(c)) m |= 0x40;
return m;
}
};




template <int N> struct __facet_id { static locale::id id; };
template <int N> locale::id __facet_id<N>::id;



template <class charT>
class ctype : public locale::facet, public ctype_base {
public:
typedef charT char_type;
explicit ctype(size_t refs = 0) : locale::facet(refs) {}
bool is(mask m, charT c) const { return do_is(m, c); }
const mask* __table() const { return 0; }
const charT* is(const charT* low, const charT* high, mask* vec) const { return do_is(low, high, vec); }
const charT* scan_is(mask m, const charT* low, const charT* high) const { return do_scan_is(m, low, high); }
const charT* scan_not(mask m, const charT* low, const charT* high) const { return do_scan_not(m, low, high); }
charT toupper(charT c) const { return do_toupper(c); }
const charT* toupper(charT* low, const charT* high) const { return do_toupper(low, high); }
charT tolower(charT c) const { return do_tolower(c); }
const charT* tolower(charT* low, const charT* high) const { return do_tolower(low, high); }
charT widen(char c) const { return do_widen(c); }
const char* widen(const char* low, const char* high, charT* to) const { return do_widen(low, high, to); }
char narrow(charT c, char dfault) const { return do_narrow(c, dfault); }
const charT* narrow(const charT* low, const charT* high, char dfault, char* to) const { return do_narrow(low, high, dfault, to); }
static locale::id id;
protected:
virtual ~ctype() {}
virtual bool do_is(mask m, charT c) const { return (__wclassify(static_cast<wint_t>(c)) & m) != 0; }
virtual const charT* do_is(const charT* low, const charT* high, mask* vec) const
{
for (; low < high; ++low, ++vec) *vec = __wclassify(static_cast<wint_t>(*low));
return high;
}
virtual const charT* do_scan_is(mask m, const charT* low, const charT* high) const { while (low < high && !do_is(m, *low)) ++low; return low; }
virtual const charT* do_scan_not(mask m, const charT* low, const charT* high) const { while (low < high && do_is(m, *low)) ++low; return low; }
virtual charT do_toupper(charT c) const { return c >= static_cast<charT>('a') && c <= static_cast<charT>('z') ? static_cast<charT>(c - ('a' - 'A')) : c; }
virtual const charT* do_toupper(charT* low, const charT* high) const { for (; low < high; ++low) *low = do_toupper(*low); return high; }
virtual charT do_tolower(charT c) const { return c >= static_cast<charT>('A') && c <= static_cast<charT>('Z') ? static_cast<charT>(c + ('a' - 'A')) : c; }
virtual const charT* do_tolower(charT* low, const charT* high) const { for (; low < high; ++low) *low = do_tolower(*low); return high; }
virtual charT do_widen(char c) const { return static_cast<charT>(static_cast<unsigned char>(c)); }
virtual const char* do_widen(const char* low, const char* high, charT* to) const { for (; low < high; ++low, ++to) *to = do_widen(*low); return high; }
virtual char do_narrow(charT c, char dfault) const { return static_cast<unsigned long>(c) < 256 ? static_cast<char>(c) : dfault; }
virtual const charT* do_narrow(const charT* low, const charT* high, char dfault, char* to) const { for (; low < high; ++low, ++to) *to = do_narrow(*low, dfault); return high; }
};
template <class charT> locale::id ctype<charT>::id;


template <>
class ctype<char> : public locale::facet, public ctype_base, public __facet_id<0> {
public:
typedef char char_type;
static const size_t table_size = 256;
explicit ctype(const mask* tab = 0, bool del = false, size_t refs = 0) : locale::facet(refs), m_table(tab ? tab : classic_table()), m_delete(tab && del) {}
bool is(mask m, char c) const { return (m_table[static_cast<unsigned char>(c)] & m) != 0; }
const mask* __table() const { return m_table; }
const char* is(const char* low, const char* high, mask* vec) const
{
for (; low < high; ++low, ++vec) *vec = m_table[static_cast<unsigned char>(*low)];
return high;
}
const char* scan_is(mask m, const char* low, const char* high) const { while (low < high && !is(m, *low)) ++low; return low; }
const char* scan_not(mask m, const char* low, const char* high) const { while (low < high && is(m, *low)) ++low; return low; }
char toupper(char c) const { return do_toupper(c); }
const char* toupper(char* low, const char* high) const { return do_toupper(low, high); }
char tolower(char c) const { return do_tolower(c); }
const char* tolower(char* low, const char* high) const { return do_tolower(low, high); }
char widen(char c) const { return do_widen(c); }
const char* widen(const char* low, const char* high, char* to) const { return do_widen(low, high, to); }
char narrow(char c, char dfault) const { return do_narrow(c, dfault); }
const char* narrow(const char* low, const char* high, char dfault, char* to) const { return do_narrow(low, high, dfault, to); }

static const mask* classic_table() throw()
{
static const mask* const table = __fill_classic();
return table;
}
static const mask* __fill_classic()
{
static mask table[256];
for (int c = 0; c < 256; ++c) table[c] = __classify(c);
return table;
}
protected:
virtual ~ctype() { if (m_delete) delete[] m_table; }
const mask* table() const throw() { return m_table; }
virtual char do_toupper(char c) const { return c >= 'a' && c <= 'z' ? static_cast<char>(c - ('a' - 'A')) : c; }
virtual const char* do_toupper(char* low, const char* high) const { for (; low < high; ++low) *low = do_toupper(*low); return high; }
virtual char do_tolower(char c) const { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; }
virtual const char* do_tolower(char* low, const char* high) const { for (; low < high; ++low) *low = do_tolower(*low); return high; }
virtual char do_widen(char c) const { return c; }
virtual const char* do_widen(const char* low, const char* high, char* to) const { for (; low < high; ++low, ++to) *to = *low; return high; }
virtual char do_narrow(char c, char) const { return c; }
virtual const char* do_narrow(const char* low, const char* high, char, char* to) const { for (; low < high; ++low, ++to) *to = *low; return high; }
private:
const mask* m_table;
bool m_delete;
};


template <class charT>
class numpunct : public locale::facet {
public:
typedef charT char_type;
typedef basic_string<charT> string_type;
explicit numpunct(size_t refs = 0) : locale::facet(refs) {}
char_type decimal_point() const { return do_decimal_point(); }
char_type thousands_sep() const { return do_thousands_sep(); }
string grouping() const { return do_grouping(); }
string_type truename() const { return do_truename(); }
string_type falsename() const { return do_falsename(); }
static locale::id id;
protected:
virtual ~numpunct() {}
virtual char_type do_decimal_point() const { return static_cast<charT>('.'); }
virtual char_type do_thousands_sep() const { return static_cast<charT>(','); }
virtual string do_grouping() const { return string(); }
virtual string_type do_truename() const { const char* s = "true"; return string_type(s, s + 4); }
virtual string_type do_falsename() const { const char* s = "false"; return string_type(s, s + 5); }
};
template <class charT> locale::id numpunct<charT>::id;


template <class charT>
class collate : public locale::facet {
public:
typedef charT char_type;
typedef basic_string<charT> string_type;
explicit collate(size_t refs = 0) : locale::facet(refs) {}
int compare(const charT* low1, const charT* high1, const charT* low2, const charT* high2) const { return do_compare(low1, high1, low2, high2); }
string_type transform(const charT* low, const charT* high) const { return do_transform(low, high); }
long hash(const charT* low, const charT* high) const { return do_hash(low, high); }
static locale::id id;
protected:
virtual ~collate() {}
virtual int do_compare(const charT* low1, const charT* high1, const charT* low2, const charT* high2) const
{
for (; low1 < high1 && low2 < high2; ++low1, ++low2) {
if (char_traits<charT>::lt(*low1, *low2)) return -1;
if (char_traits<charT>::lt(*low2, *low1)) return 1;
}
return low2 < high2 ? -1 : low1 < high1 ? 1 : 0;
}
virtual string_type do_transform(const charT* low, const charT* high) const { return string_type(low, high); }
virtual long do_hash(const charT* low, const charT* high) const
{
unsigned long h = 0;
for (; low < high; ++low) h = (h << 5) + h + static_cast<unsigned long>(*low);
return static_cast<long>(h);
}
};
template <class charT> locale::id collate<charT>::id;



inline locale::__imp* locale::__make_classic()
{
__imp* imp = __new_imp("C");
++imp->refs;
__install(imp, new std::ctype<char>(0, false, 1), std::ctype<char>::id.__index());
__install(imp, new std::ctype<wchar_t>(1), std::ctype<wchar_t>::id.__index());
__install(imp, new numpunct<char>(1), numpunct<char>::id.__index());
__install(imp, new numpunct<wchar_t>(1), numpunct<wchar_t>::id.__index());
__install(imp, new std::collate<char>(1), std::collate<char>::id.__index());
__install(imp, new std::collate<wchar_t>(1), std::collate<wchar_t>::id.__index());
return imp;
}
inline locale::__imp* locale::__classic_imp()
{
static __imp* const imp = __make_classic();
return imp;
}

inline const locale& locale::classic()
{
static const locale* const c = new locale(__classic_ref());
return *c;
}


template <class charT> const ctype<charT>* __classic_ctype()
{
static const ctype<charT>* const p = &use_facet<ctype<charT> >(locale::classic());
return p;
}



inline locale::locale(const char* name) : m_imp(0)
{
if (!name) throw runtime_error("locale: null name");
m_imp = name[0] == 'C' && name[1] == 0 ? __classic_ref() : __named_imp(name);
}



inline locale locale::global(const locale& loc)
{
__imp*& g = __global_imp();
locale old(g);
cppparse_interlocked_increment(&old.m_imp->refs);
cppparse_interlocked_increment(&loc.m_imp->refs);
g = loc.m_imp;

if (loc.m_imp->name != "*") {
if (loc.m_imp->name != "C") __c_locale_given() = 1;
setlocale(0, loc.m_imp->name.c_str());
}
return old;
}

template <class charT, class traits, class Allocator>
bool locale::operator()(const basic_string<charT, traits, Allocator>& a, const basic_string<charT, traits, Allocator>& b) const
{
return use_facet<std::collate<charT> >(*this).compare(a.data(), a.data() + a.size(), b.data(), b.data() + b.size()) < 0;
}
inline bool locale::operator()(const string& a, const string& b) const
{
return use_facet<std::collate<char> >(*this).compare(a.data(), a.data() + a.size(), b.data(), b.data() + b.size()) < 0;
}
inline bool locale::operator()(const wstring& a, const wstring& b) const
{
return use_facet<std::collate<wchar_t> >(*this).compare(a.data(), a.data() + a.size(), b.data(), b.data() + b.size()) < 0;
}

}
namespace std {

class ios_base {
public:
class failure : public exception {
public:
explicit failure(const string& msg) : m_msg(msg) {}
virtual ~failure() {}
virtual const char* what() const { return m_msg.c_str(); }
private:
string m_msg;
};

typedef int fmtflags;
static const fmtflags skipws = 0x0001, unitbuf = 0x0002, uppercase = 0x0004, showbase = 0x0008, showpoint = 0x0010, showpos = 0x0020,
left = 0x0040, right = 0x0080, internal = 0x0100, dec = 0x0200, oct = 0x0400, hex = 0x0800,
scientific = 0x1000, fixed = 0x2000, boolalpha = 0x4000,
adjustfield = 0x01c0, basefield = 0x0e00, floatfield = 0x3000;
typedef int iostate;
static const iostate goodbit = 0, eofbit = 1, failbit = 2, badbit = 4;
typedef int openmode;
static const openmode in = 0x01, out = 0x02, ate = 0x04, app = 0x08, trunc = 0x10, binary = 0x20;
typedef int seekdir;
static const seekdir beg = 0, cur = 1, end = 2;

class Init {
public:
Init() {}
~Init() {}
};

fmtflags flags() const { return m_flags; }
fmtflags flags(fmtflags f) { fmtflags old = m_flags; m_flags = f; return old; }
fmtflags setf(fmtflags f) { fmtflags old = m_flags; m_flags |= f; return old; }
fmtflags setf(fmtflags f, fmtflags mask) { fmtflags old = m_flags; m_flags = (m_flags & ~mask) | (f & mask); return old; }
void unsetf(fmtflags mask) { m_flags &= ~mask; }
streamsize precision() const { return m_precision; }
streamsize precision(streamsize p) { streamsize old = m_precision; m_precision = p; return old; }
streamsize width() const { return m_width; }
streamsize width(streamsize w) { streamsize old = m_width; m_width = w; return old; }

locale imbue(const locale& loc) { locale old = m_loc; m_loc = loc; __call(imbue_event); return old; }
locale getloc() const { return m_loc; }

static int xalloc() { static long volatile next = 0; return static_cast<int>(cppparse_interlocked_increment(&next) - 1); }
long& iword(int index) { __grow(index); return index < m_words ? m_iwords[index] : m_iwordError; }
void*& pword(int index) { __grow(index); return index < m_words ? m_pwords[index] : m_pwordError; }

enum event { erase_event, imbue_event, copyfmt_event };
typedef void (*event_callback)(event, ios_base&, int index);
void register_callback(event_callback fn, int index)
{
if (m_callbacks == m_callbackCap) {
int cap = m_callbackCap ? m_callbackCap * 2 : 4;
__callback* c = static_cast<__callback*>(malloc(cap * sizeof(__callback)));
for (int i = 0; i < m_callbacks; ++i) c[i] = m_callbackList[i];
free(m_callbackList);
m_callbackList = c;
m_callbackCap = cap;
}
m_callbackList[m_callbacks].fn = fn;
m_callbackList[m_callbacks].index = index;
++m_callbacks;
}

static bool sync_with_stdio(bool = true) { return true; }


virtual ~ios_base()
{
if (m_callbacks) __call(erase_event);
if (m_iwords) free(m_iwords);
if (m_pwords) free(m_pwords);
if (m_callbackList) free(m_callbackList);
}

protected:
ios_base() : m_flags(skipws | dec), m_precision(6), m_width(0), m_loc(), m_iwords(0), m_pwords(0), m_words(0),
m_iwordError(0), m_pwordError(0), m_callbackList(0), m_callbacks(0), m_callbackCap(0) {}

void __copy_base(const ios_base& o)
{
__call(erase_event);
m_flags = o.m_flags;
m_precision = o.m_precision;
m_width = o.m_width;
m_loc = o.m_loc;
if (o.m_words > 0) __grow(o.m_words - 1);
for (int i = 0; i < m_words; ++i) { m_iwords[i] = i < o.m_words ? o.m_iwords[i] : 0; m_pwords[i] = i < o.m_words ? o.m_pwords[i] : 0; }
}
void __call(event ev) { for (int i = m_callbacks; i > 0; --i) m_callbackList[i - 1].fn(ev, *this, m_callbackList[i - 1].index); }

fmtflags m_flags;
streamsize m_precision;
streamsize m_width;
locale m_loc;

private:
ios_base(const ios_base&);
ios_base& operator=(const ios_base&);
struct __callback { event_callback fn; int index; };
void __grow(int index)
{
if (index < m_words || index < 0) return;
int n = index + 1 < 8 ? 8 : index + 1;
long* iw = static_cast<long*>(malloc(n * sizeof(long)));
void** pw = static_cast<void**>(malloc(n * sizeof(void*)));
if (!iw || !pw) { free(iw); free(pw); return; }
for (int i = 0; i < n; ++i) { iw[i] = i < m_words ? m_iwords[i] : 0; pw[i] = i < m_words ? m_pwords[i] : 0; }
free(m_iwords);
free(m_pwords);
m_iwords = iw;
m_pwords = pw;
m_words = n;
}
long* m_iwords;
void** m_pwords;
int m_words;
long m_iwordError;
void* m_pwordError;
__callback* m_callbackList;
int m_callbacks;
int m_callbackCap;
};

}
namespace std {

template <class charT, class traits = char_traits<charT> >
class basic_streambuf {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;

virtual ~basic_streambuf() {}


locale pubimbue(const locale& loc) { locale old = m_loc; imbue(loc); m_loc = loc; return old; }
locale getloc() const { return m_loc; }

basic_streambuf* pubsetbuf(char_type* s, streamsize n) { return setbuf(s, n); }
pos_type pubseekoff(off_type off, ios_base::seekdir way, ios_base::openmode which = ios_base::in | ios_base::out) { return seekoff(off, way, which); }
pos_type pubseekpos(pos_type sp, ios_base::openmode which = ios_base::in | ios_base::out) { return seekpos(sp, which); }
int pubsync() { return sync(); }

streamsize in_avail() { return __gnext < __gend ? static_cast<streamsize>(__gend - __gnext) : showmanyc(); }
int_type snextc()
{
if (__gnext < __gend) {
if (++__gnext < __gend) return traits::to_int_type(*__gnext);
return underflow();
}
return traits::eq_int_type(uflow(), traits::eof()) ? traits::eof() : sgetc();
}
int_type sbumpc() { return __gnext < __gend ? traits::to_int_type(*__gnext++) : uflow(); }
int_type sgetc() { return __gnext < __gend ? traits::to_int_type(*__gnext) : underflow(); }
streamsize sgetn(char_type* s, streamsize n) { return xsgetn(s, n); }

int_type sputbackc(char_type c)
{
if (__gbeg < __gnext && traits::eq(c, __gnext[-1])) return traits::to_int_type(*--__gnext);
return pbackfail(traits::to_int_type(c));
}
int_type sungetc() { return __gbeg < __gnext ? traits::to_int_type(*--__gnext) : pbackfail(traits::eof()); }

int_type sputc(char_type c)
{
if (__pnext < __pend) { *__pnext++ = c; return traits::to_int_type(c); }
return overflow(traits::to_int_type(c));
}
streamsize sputn(const char_type* s, streamsize n) { return xsputn(s, n); }


char_type* __gbeg;
char_type* __gnext;
char_type* __gend;
char_type* __pbeg;
char_type* __pnext;
char_type* __pend;

protected:
basic_streambuf() : __gbeg(0), __gnext(0), __gend(0), __pbeg(0), __pnext(0), __pend(0), m_loc() {}


char_type* eback() const { return __gbeg; }
char_type* gptr() const { return __gnext; }
char_type* egptr() const { return __gend; }
void gbump(int n) { __gnext += n; }
void setg(char_type* gbeg, char_type* gnext, char_type* gend) { __gbeg = gbeg; __gnext = gnext; __gend = gend; }
char_type* pbase() const { return __pbeg; }
char_type* pptr() const { return __pnext; }
char_type* epptr() const { return __pend; }
void pbump(int n) { __pnext += n; }
void setp(char_type* pbeg, char_type* pend) { __pbeg = pbeg; __pnext = pbeg; __pend = pend; }


virtual void imbue(const locale&) {}
virtual basic_streambuf* setbuf(char_type*, streamsize) { return this; }
virtual pos_type seekoff(off_type, ios_base::seekdir, ios_base::openmode = ios_base::in | ios_base::out) { return pos_type(off_type(-1)); }
virtual pos_type seekpos(pos_type, ios_base::openmode = ios_base::in | ios_base::out) { return pos_type(off_type(-1)); }
virtual int sync() { return 0; }
virtual streamsize showmanyc() { return 0; }
virtual streamsize xsgetn(char_type* s, streamsize n)
{
streamsize i = 0;
while (i < n) {
if (__gnext < __gend) {
streamsize k = static_cast<streamsize>(__gend - __gnext);
if (k > n - i) k = n - i;
memcpy(s + i, __gnext, static_cast<size_t>(k) * sizeof(char_type));
__gnext += k;
i += k;
continue;
}
int_type c = uflow();
if (traits::eq_int_type(c, traits::eof())) break;
s[i++] = traits::to_char_type(c);
}
return i;
}
virtual int_type underflow() { return traits::eof(); }

virtual int_type uflow()
{
if (traits::eq_int_type(underflow(), traits::eof()) || !(__gnext < __gend)) return traits::eof();
return traits::to_int_type(*__gnext++);
}
virtual int_type pbackfail(int_type = traits::eof()) { return traits::eof(); }
virtual streamsize xsputn(const char_type* s, streamsize n)
{
streamsize i = 0;
while (i < n) {
if (__pnext < __pend) {
streamsize k = static_cast<streamsize>(__pend - __pnext);
if (k > n - i) k = n - i;
memcpy(__pnext, s + i, static_cast<size_t>(k) * sizeof(char_type));
__pnext += k;
i += k;
continue;
}
if (traits::eq_int_type(overflow(traits::to_int_type(s[i])), traits::eof())) break;
++i;
}
return i;
}
virtual int_type overflow(int_type = traits::eof()) { return traits::eof(); }

private:
basic_streambuf(const basic_streambuf&);
basic_streambuf& operator=(const basic_streambuf&);
locale m_loc;
};

typedef basic_streambuf<char, char_traits<char> > streambuf;
typedef basic_streambuf<wchar_t, char_traits<wchar_t> > wstreambuf;

}
namespace std {

template <class charT, class traits> class basic_ostream;
template <class charT, class traits> class ostreambuf_iterator;
template <class charT, class OutputIterator> struct __num_put_id;

template <class charT, class traits = char_traits<charT> >
class basic_ios : public ios_base {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;

operator void*() const { return fail() ? 0 : const_cast<basic_ios*>(this); }
bool operator!() const { return fail(); }
iostate rdstate() const { return m_state; }
void clear(iostate state = goodbit)
{
m_state = state;
if (!m_sb) m_state |= badbit;
if (m_state & m_except) __throw_failure(m_state & m_except);
}
void setstate(iostate state) { clear(m_state | state); }
bool good() const { return m_state == 0; }
bool eof() const { return (m_state & eofbit) != 0; }
bool fail() const { return (m_state & (failbit | badbit)) != 0; }
bool bad() const { return (m_state & badbit) != 0; }
iostate exceptions() const { return m_except; }
void exceptions(iostate except) { m_except = except; clear(m_state); }

explicit basic_ios(basic_streambuf<charT, traits>* sb) : m_plain(true), m_classic(true), m_numput(0) { init(sb); }
virtual ~basic_ios() {}

basic_ostream<charT, traits>* tie() const { return m_tie; }
basic_ostream<charT, traits>* tie(basic_ostream<charT, traits>* o) { basic_ostream<charT, traits>* old = m_tie; m_tie = o; return old; }
basic_streambuf<charT, traits>* rdbuf() const { return m_sb; }
basic_streambuf<charT, traits>* rdbuf(basic_streambuf<charT, traits>* sb) { basic_streambuf<charT, traits>* old = m_sb; m_sb = sb; clear(); return old; }
basic_ios& copyfmt(const basic_ios& o)
{
if (this == &o) return *this;
__copy_base(o);
m_tie = o.m_tie;
m_fill = o.m_fill;
__cache();
__call(copyfmt_event);
exceptions(o.m_except);
return *this;
}
char_type fill() const { return m_fill; }
char_type fill(char_type c) { char_type old = m_fill; m_fill = c; return old; }
locale imbue(const locale& loc)
{
locale old = ios_base::imbue(loc);
__cache();
if (m_sb) m_sb->pubimbue(loc);
return old;
}
char narrow(char_type c, char dfault) const { return m_ctype->narrow(c, dfault); }
char_type widen(char c) const { return m_ctype->widen(c); }


char_type __decimal_point() const { return m_decimal; }
char_type __thousands_sep() const { return m_thousands; }
const string& __grouping() const { return m_grouping; }
const ctype<charT>& __ctype() const { return *m_ctype; }

protected:
basic_ios() : m_state(badbit), m_except(goodbit), m_fill(), m_tie(0), m_sb(0), m_ctype(0), m_decimal(), m_thousands(), m_plain(true), m_classic(true), m_numput(0) {}
void init(basic_streambuf<charT, traits>* sb)
{
m_sb = sb;
m_tie = 0;
m_state = goodbit;
if (!sb) m_state = badbit;
m_except = goodbit;
m_flags = skipws | dec;
m_width = 0;
m_precision = 6;
m_fill = __cache() ? static_cast<charT>(' ') : widen(' ');
}

private:
basic_ios(const basic_ios&);
basic_ios& operator=(const basic_ios&);

bool __cache()
{
if (m_loc.__classic()) {
m_classic = true;
m_numput = 0;
m_ctype = __classic_ctype<charT>();
m_decimal = static_cast<charT>('.');
m_thousands = static_cast<charT>(',');
if (!m_plain) m_grouping.clear();
m_plain = true;
return true;
}
m_classic = false;
m_numput = m_loc.__facet(__num_put_id<charT, ostreambuf_iterator<charT, traits> >::id.__index());
m_ctype = &use_facet<ctype<charT> >(m_loc);
const numpunct<charT>& np = use_facet<numpunct<charT> >(m_loc);
if (&np == &use_facet<numpunct<charT> >(locale::classic())) {
m_decimal = static_cast<charT>('.');
m_thousands = static_cast<charT>(',');
m_grouping.clear();
m_plain = true;
return false;
}
m_decimal = np.decimal_point();
m_thousands = np.thousands_sep();
m_grouping = np.grouping();
m_plain = m_grouping.empty() && m_decimal == static_cast<charT>('.');
return false;
}
static void __throw_failure(iostate s)
{
throw failure(s & badbit ? "ios_base::badbit set" : s & failbit ? "ios_base::failbit set" : "ios_base::eofbit set");
}

protected:

iostate m_state;
iostate m_except;
char_type m_fill;
basic_ostream<charT, traits>* m_tie;
basic_streambuf<charT, traits>* m_sb;
const ctype<charT>* m_ctype;
char_type m_decimal;
char_type m_thousands;
string m_grouping;
bool m_plain;
bool m_classic;
const locale::facet* m_numput;
};


inline ios_base& boolalpha(ios_base& b) { b.setf(ios_base::boolalpha); return b; }
inline ios_base& noboolalpha(ios_base& b) { b.unsetf(ios_base::boolalpha); return b; }
inline ios_base& showbase(ios_base& b) { b.setf(ios_base::showbase); return b; }
inline ios_base& noshowbase(ios_base& b) { b.unsetf(ios_base::showbase); return b; }
inline ios_base& showpoint(ios_base& b) { b.setf(ios_base::showpoint); return b; }
inline ios_base& noshowpoint(ios_base& b) { b.unsetf(ios_base::showpoint); return b; }
inline ios_base& showpos(ios_base& b) { b.setf(ios_base::showpos); return b; }
inline ios_base& noshowpos(ios_base& b) { b.unsetf(ios_base::showpos); return b; }
inline ios_base& skipws(ios_base& b) { b.setf(ios_base::skipws); return b; }
inline ios_base& noskipws(ios_base& b) { b.unsetf(ios_base::skipws); return b; }
inline ios_base& uppercase(ios_base& b) { b.setf(ios_base::uppercase); return b; }
inline ios_base& nouppercase(ios_base& b) { b.unsetf(ios_base::uppercase); return b; }
inline ios_base& unitbuf(ios_base& b) { b.setf(ios_base::unitbuf); return b; }
inline ios_base& nounitbuf(ios_base& b) { b.unsetf(ios_base::unitbuf); return b; }
inline ios_base& internal(ios_base& b) { b.setf(ios_base::internal, ios_base::adjustfield); return b; }
inline ios_base& left(ios_base& b) { b.setf(ios_base::left, ios_base::adjustfield); return b; }
inline ios_base& right(ios_base& b) { b.setf(ios_base::right, ios_base::adjustfield); return b; }
inline ios_base& dec(ios_base& b) { b.setf(ios_base::dec, ios_base::basefield); return b; }
inline ios_base& hex(ios_base& b) { b.setf(ios_base::hex, ios_base::basefield); return b; }
inline ios_base& oct(ios_base& b) { b.setf(ios_base::oct, ios_base::basefield); return b; }
inline ios_base& fixed(ios_base& b) { b.setf(ios_base::fixed, ios_base::floatfield); return b; }
inline ios_base& scientific(ios_base& b) { b.setf(ios_base::scientific, ios_base::floatfield); return b; }

}
namespace std {

template <class charT, class traits> class basic_istream;
template <class charT, class traits> class basic_ostream;


template <class charT, class traits = char_traits<charT> >
class istreambuf_iterator {
public:
typedef input_iterator_tag iterator_category;
typedef charT value_type;
typedef typename traits::off_type difference_type;
typedef charT* pointer;
typedef charT reference;
typedef charT char_type;
typedef traits traits_type;
typedef typename traits::int_type int_type;
typedef basic_streambuf<charT, traits> streambuf_type;
typedef basic_istream<charT, traits> istream_type;
istreambuf_iterator() throw() : m_sb(0), m_got(false), m_c() {}
istreambuf_iterator(istream_type& s) throw() : m_sb(s.rdbuf()), m_got(false), m_c() {}
istreambuf_iterator(streambuf_type* s) throw() : m_sb(s), m_got(false), m_c() {}
charT operator*() const { peek(); return m_c; }
istreambuf_iterator& operator++() { if (m_sb) m_sb->sbumpc(); m_got = false; return *this; }
istreambuf_iterator operator++(int) { peek(); istreambuf_iterator t(*this); ++*this; return t; }
bool equal(const istreambuf_iterator& b) const { return atEnd() == b.atEnd(); }
private:
void peek() const
{
if (m_got || !m_sb) return;
int_type c = m_sb->sgetc();
if (traits::eq_int_type(c, traits::eof())) m_sb = 0; else { m_c = traits::to_char_type(c); m_got = true; }
}
bool atEnd() const { if (m_got) return false; peek(); return m_sb == 0; }
mutable streambuf_type* m_sb;
mutable bool m_got;
mutable charT m_c;
};
template <class charT, class traits>
bool operator==(const istreambuf_iterator<charT, traits>& a, const istreambuf_iterator<charT, traits>& b) { return a.equal(b); }
template <class charT, class traits>
bool operator!=(const istreambuf_iterator<charT, traits>& a, const istreambuf_iterator<charT, traits>& b) { return !a.equal(b); }


template <class charT, class traits = char_traits<charT> >
class ostreambuf_iterator {
public:
typedef output_iterator_tag iterator_category;
typedef void value_type; typedef void difference_type; typedef void pointer; typedef void reference;
typedef charT char_type;
typedef traits traits_type;
typedef basic_streambuf<charT, traits> streambuf_type;
typedef basic_ostream<charT, traits> ostream_type;
ostreambuf_iterator(ostream_type& s) throw() : m_sb(s.rdbuf()), m_failed(false) {}
ostreambuf_iterator(streambuf_type* s) throw() : m_sb(s), m_failed(false) {}
ostreambuf_iterator& operator=(charT c)
{
if (!m_failed && (!m_sb || traits::eq_int_type(m_sb->sputc(c), traits::eof()))) m_failed = true;
return *this;
}
ostreambuf_iterator& operator*() { return *this; }
ostreambuf_iterator& operator++() { return *this; }
ostreambuf_iterator& operator++(int) { return *this; }
bool failed() const throw() { return m_failed; }
private:
streambuf_type* m_sb;
bool m_failed;
};



struct __decimal_digits {
char intDigits[320];
int intCount;
int used;
unsigned int num[36];
int bits;

explicit __decimal_digits(double v) : intCount(0), used(0), bits(0)
{
__cppparse_uint64 raw;
memcpy(&raw, &v, sizeof raw);
const __cppparse_uint64 one = 1;
int biased = static_cast<int>((raw >> 52) & 0x7FF);
__cppparse_uint64 mant = raw & ((one << 52) - 1);
if (biased != 0) mant |= one << 52;
int e = biased != 0 ? biased - 1075 : -1074;
for (int i = 0; i < 36; ++i) num[i] = 0;
if (mant == 0) return;
if (e >= 0) { shiftedWhole(mant, e); return; }
bits = -e;
__cppparse_uint64 whole = bits < 64 ? mant >> bits : 0;
__cppparse_uint64 frac = bits < 64 ? mant & ((one << bits) - 1) : mant;
num[0] = static_cast<unsigned int>(frac);
num[1] = static_cast<unsigned int>(frac >> 32);
char tmp[24];
int k = 0;
while (whole > 0) { tmp[k++] = static_cast<char>('0' + whole % 10); whole /= 10; }
while (k > 0) intDigits[intCount++] = tmp[--k];
}

void shiftedWhole(__cppparse_uint64 mant, int e)
{
unsigned int limb[40];
int n = 0;
while (mant > 0) { limb[n++] = static_cast<unsigned int>(mant % 1000000000); mant /= 1000000000; }
for (int s = 0; s < e; ++s) {
unsigned int carry = 0;
for (int i = 0; i < n; ++i) { unsigned int t = limb[i] * 2 + carry; carry = t >= 1000000000 ? 1 : 0; limb[i] = t - carry * 1000000000; }
if (carry) limb[n++] = 1;
}
char tmp[16];
int k = 0;
unsigned int top = limb[n - 1];
while (top > 0) { tmp[k++] = static_cast<char>('0' + top % 10); top /= 10; }
while (k > 0) intDigits[intCount++] = tmp[--k];
for (int i = n - 2; i >= 0; --i) {
unsigned int x = limb[i];
for (int d = 8; d >= 0; --d) { intDigits[intCount + d] = static_cast<char>('0' + x % 10); x /= 10; }
intCount += 9;
}
}
int fractionDigit()
{
if (bits == 0) return 0;
const int limb = bits / 32, shift = bits % 32;
__cppparse_uint64 carry = 0;
for (int i = 0; i <= limb + 1; ++i) { __cppparse_uint64 t = static_cast<__cppparse_uint64>(num[i]) * 10 + carry; num[i] = static_cast<unsigned int>(t); carry = t >> 32; }
__cppparse_uint64 high = num[limb] | (static_cast<__cppparse_uint64>(num[limb + 1]) << 32);
int d = static_cast<int>((high >> shift) & 15);
num[limb] &= shift ? (static_cast<unsigned int>(1) << shift) - 1 : 0;
num[limb + 1] = 0;
return d;
}
int digit() { return used < intCount ? intDigits[used++] - '0' : fractionDigit(); }
bool restIsZero() const
{
for (int i = used; i < intCount; ++i) if (intDigits[i] != '0') return false;
for (int i = 0; i < 36; ++i) if (num[i]) return false;
return true;
}

bool roundsUp(int lastDigit)
{
int d = digit();
if (d != 5) return d > 5;
return !restIsZero() || (lastDigit & 1) != 0;
}
};



struct __number_text {




static char* integer(__cppparse_uint64 u, bool negative, bool isSigned, ios_base::fmtflags f, char* end, size_t& n)
{
char* p = end;
size_t k = 0;
if (!(f & (ios_base::hex | ios_base::oct))) {
if (u <= 0xFFFFFFFFu) {
__cppparse_uint64 v = u;
do {
const __cppparse_uint64 q = (v * static_cast<__cppparse_uint64>(0xCCCCCCCDu)) >> 35;
*--p = static_cast<char>('0' + (v - q * 10));
v = q;
++k;
} while (v != 0);
} else {
do { *--p = static_cast<char>('0' + u % 10); u /= 10; ++k; } while (u != 0);
}
if (negative) { *--p = '-'; ++k; }
else if (isSigned && (f & ios_base::showpos)) { *--p = '+'; ++k; }
n = k;
return p;
}
const bool upper = (f & ios_base::uppercase) != 0;
if (f & ios_base::hex) {
const bool zero = u == 0;
const char* digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
do { *--p = digits[u & 15]; u >>= 4; ++k; } while (u != 0);
if ((f & ios_base::showbase) && !zero) { *--p = upper ? 'X' : 'x'; *--p = '0'; k += 2; }
} else {
do { *--p = static_cast<char>('0' + (u & 7)); u >>= 3; ++k; } while (u != 0);
if ((f & ios_base::showbase) && *p != '0') { *--p = '0'; ++k; }
}
if (negative) { *--p = '-'; ++k; }
n = k;
return p;
} static void digits(__cppparse_uint64 u, char* out, size_t& n)
{
char tmp[24];
size_t k = 0;
if (u == 0) tmp[k++] = '0';
while (u > 0) { tmp[k++] = static_cast<char>('0' + u % 10); u /= 10; }
while (k > 0) out[n++] = tmp[--k];
}

static bool roundDigitsUp(char* d, int digitCount)
{
int i = digitCount - 1;
while (i >= 0 && d[i] == '9') { d[i] = '0'; --i; }
if (i < 0) return false;
++d[i];
return true;
}


static void fixedDigits(double v, int p, bool point, char* out, size_t& n)
{
__decimal_digits g(v);
char d[340];
int whole = g.intCount, digitCount = 0;
while (digitCount < whole + p) d[digitCount++] = static_cast<char>('0' + g.digit());
if (g.roundsUp(digitCount > 0 ? d[digitCount - 1] - '0' : 0) && !roundDigitsUp(d, digitCount)) {
for (int k = digitCount; k > 0; --k) d[k] = d[k - 1];
d[0] = '1';
++digitCount;
++whole;
}
if (whole == 0) out[n++] = '0';
for (int i = 0; i < whole; ++i) out[n++] = d[i];
if (p > 0 || point) out[n++] = '.';
for (int i = whole; i < digitCount; ++i) out[n++] = d[i];
}

static int scientificDigits(double v, int p, bool point, char* out, size_t& n, bool upper)
{
__decimal_digits g(v);
char d[340];
int e = 0;
int first = g.digit();
if (g.intCount > 0) e = g.intCount - 1;
else if (v > 0) { e = -1; while (first == 0) { first = g.digit(); --e; } }
d[0] = static_cast<char>('0' + first);
int digitCount = 1;
while (digitCount < p + 1) d[digitCount++] = static_cast<char>('0' + g.digit());
if (g.roundsUp(d[digitCount - 1] - '0') && !roundDigitsUp(d, digitCount)) { d[0] = '1'; ++e; }
out[n++] = d[0];
if (p > 0 || point) out[n++] = '.';
for (int i = 1; i < digitCount; ++i) out[n++] = d[i];
const int exponent = e;
out[n++] = upper ? 'E' : 'e';
out[n++] = e < 0 ? '-' : '+';
if (e < 0) e = -e;
if (e < 10) out[n++] = '0';
digits(static_cast<__cppparse_uint64>(e), out, n);
return exponent;
}
static void stripZeros(char* out, size_t& n, size_t from)
{

size_t end = n;
size_t expAt = n;
for (size_t i = from; i < n; ++i) if (out[i] == 'e' || out[i] == 'E') { expAt = i; break; }
bool hasPoint = false;
for (size_t i = from; i < expAt; ++i) if (out[i] == '.') hasPoint = true;
if (!hasPoint) return;
size_t cut = expAt;
while (cut > from && out[cut - 1] == '0') --cut;
if (cut > from && out[cut - 1] == '.') --cut;
if (cut < expAt) { for (size_t i = expAt; i < end; ++i) out[cut + i - expAt] = out[i]; n = cut + (end - expAt); }
}
static size_t floating(double v, ios_base::fmtflags f, streamsize precision, char* out )
{
size_t n = 0;
if (v != v) { out[n++] = 'n'; out[n++] = 'a'; out[n++] = 'n'; return n; }
if (v < 0 || (v == 0 && 1 / v < 0)) { out[n++] = '-'; v = -v; }
else if (f & ios_base::showpos) out[n++] = '+';
if (v > 1.7976931348623157e308) { out[n++] = 'i'; out[n++] = 'n'; out[n++] = 'f'; return n; }
int p = static_cast<int>(precision);
if (p < 0) p = 6;
if (p > 300) p = 300;
bool upper = (f & ios_base::uppercase) != 0;
bool point = (f & ios_base::showpoint) != 0;
size_t from = n;
if ((f & ios_base::floatfield) == ios_base::fixed) { if (v < 1e19) fixedDigits(v, p, point, out, n); else scientificDigits(v, p, point, out, n, upper); return n; }
if ((f & ios_base::floatfield) == ios_base::scientific) { scientificDigits(v, p, point, out, n, upper); return n; }
if (p == 0) p = 1;

char sci[340];
size_t sn = 0;
int e = scientificDigits(v, p - 1, point, sci, sn, upper);
if (e < -4 || e >= p) { memcpy(out + n, sci, sn); n += sn; }
else fixedDigits(v, p - 1 - e, point, out, n);
if (!(f & ios_base::showpoint)) stripZeros(out, n, from);
return n;
}
static char* pointer(const void* v, char* end)
{
__cppparse_uint64 u = reinterpret_cast<__cppparse_uint64>(v);
char* p = end;
for (int i = 0; i < 16; ++i) { int d = static_cast<int>(u & 15); *--p = static_cast<char>(d < 10 ? '0' + d : 'A' + d - 10); u >>= 4; }
return p;
}
};





template <class charT> struct __num_layout {
static size_t make(const char* s, size_t n, bool number, const ctype<charT>* ct, charT point, charT sep, const char* grouping, charT* out, size_t& split)
{
split = 0;
if (n > 0 && (s[0] == '-' || s[0] == '+')) split = 1;
if (n > split + 1 && s[split] == '0' && (s[split + 1] == 'x' || s[split + 1] == 'X')) split += 2;
size_t k = 0;
if (number && grouping[0] > 0 && grouping[0] < 127) {
size_t start = split;
while (start < n && (s[start] < '0' || s[start] > '9') && !(split > 1 && ((s[start] >= 'a' && s[start] <= 'f') || (s[start] >= 'A' && s[start] <= 'F')))) ++start;
size_t stop = start;
const bool hexDigits = split >= 2 && (s[split - 1] == 'x' || s[split - 1] == 'X');
while (stop < n && ((s[stop] >= '0' && s[stop] <= '9') || (hexDigits && ((s[stop] >= 'a' && s[stop] <= 'f') || (s[stop] >= 'A' && s[stop] <= 'F'))))) ++stop;
bool sep_[500];
for (size_t i = 0; i < n; ++i) sep_[i] = false;
size_t gi = 0, count = 0;
int size = grouping[0];
for (size_t i = stop; i > start; --i) {
if (count == static_cast<size_t>(size) && size > 0 && size < 127) {
sep_[i] = true;
count = 0;
if (grouping[gi + 1] != 0) size = grouping[++gi];
}
++count;
}
for (size_t i = 0; i < n; ++i) {
if (sep_[i]) out[k++] = sep;
out[k++] = s[i] == '.' ? point : (ct ? ct->widen(s[i]) : static_cast<charT>(static_cast<unsigned char>(s[i])));
}
return k;
}
for (size_t i = 0; i < n; ++i) out[k++] = number && s[i] == '.' ? point : (ct ? ct->widen(s[i]) : static_cast<charT>(static_cast<unsigned char>(s[i])));
return k;
}
};




template <class charT, class OutputIterator> struct __num_put_id { static locale::id id; };
template <class charT, class OutputIterator> locale::id __num_put_id<charT, OutputIterator>::id;
template <class charT, class InputIterator> struct __num_get_id { static locale::id id; };
template <class charT, class InputIterator> locale::id __num_get_id<charT, InputIterator>::id;


template <class charT, class OutputIterator = ostreambuf_iterator<charT> >
class num_put : public locale::facet, public __num_put_id<charT, OutputIterator> {
public:
typedef charT char_type;
typedef OutputIterator iter_type;
explicit num_put(size_t refs = 0) : locale::facet(refs) {}
iter_type put(iter_type s, ios_base& f, char_type fill, bool v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, long v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, unsigned long v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, __cppparse_int64 v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, __cppparse_uint64 v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, double v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, long double v) const { return do_put(s, f, fill, v); }
iter_type put(iter_type s, ios_base& f, char_type fill, const void* v) const { return do_put(s, f, fill, v); }

protected:
virtual ~num_put() {}
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, bool v) const
{
if (!(f.flags() & ios_base::boolalpha)) return do_put(s, f, fill, static_cast<long>(v));
const locale loc = f.getloc();
const numpunct<charT>& np = use_facet<numpunct<charT> >(loc);
const basic_string<charT> t = v ? np.truename() : np.falsename();
return __pad(s, f, fill, t.data(), t.size(), 0);
}
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, long v) const { return __put_signed(s, f, fill, v); }
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, unsigned long v) const { return __put_unsigned(s, f, fill, v); }
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, __cppparse_int64 v) const { return __put_signed(s, f, fill, v); }
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, __cppparse_uint64 v) const { return __put_unsigned(s, f, fill, v); }
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, double v) const
{
char buf[400];
const size_t n = __number_text::floating(v, f.flags(), f.precision(), buf);
return __text(s, f, fill, buf, n, true);
}
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, long double v) const { return do_put(s, f, fill, static_cast<double>(v)); }
virtual iter_type do_put(iter_type s, ios_base& f, char_type fill, const void* v) const
{
char buf[16];
const char* p = __number_text::pointer(v, buf + 16);
return __text(s, f, fill, p, 16, false);
}
private:

iter_type __put_signed(iter_type s, ios_base& f, char_type fill, __cppparse_int64 v) const
{
char buf[72];
const char* p;
size_t n = 0;
if (f.flags() & (ios_base::hex | ios_base::oct)) p = __number_text::integer(static_cast<__cppparse_uint64>(v), false, false, f.flags(), buf + 72, n);
else if (v < 0) p = __number_text::integer(static_cast<__cppparse_uint64>(-(v + 1)) + 1, true, true, f.flags(), buf + 72, n);
else p = __number_text::integer(static_cast<__cppparse_uint64>(v), false, true, f.flags(), buf + 72, n);
return __text(s, f, fill, p, n, true);
}
iter_type __put_unsigned(iter_type s, ios_base& f, char_type fill, __cppparse_uint64 v) const
{
char buf[72];
size_t n = 0;
const char* p = __number_text::integer(v, false, false, f.flags(), buf + 72, n);
return __text(s, f, fill, p, n, true);
}

iter_type __text(iter_type s, ios_base& f, char_type fill, const char* text, size_t n, bool number) const
{
const locale loc = f.getloc();
const ctype<charT>& ct = use_facet<ctype<charT> >(loc);
const numpunct<charT>& np = use_facet<numpunct<charT> >(loc);
const string grouping = np.grouping();
charT out[800];
size_t split = 0;
const size_t k = __num_layout<charT>::make(text, n, number, &ct, np.decimal_point(), np.thousands_sep(), grouping.c_str(), out, split);
return __pad(s, f, fill, out, k, split);
}

iter_type __pad(iter_type s, ios_base& f, char_type fill, const charT* text, size_t n, size_t split) const
{
const streamsize w = f.width();
f.width(0);
size_t pad = w > 0 && static_cast<size_t>(w) > n ? static_cast<size_t>(w) - n : 0;
const ios_base::fmtflags adjust = f.flags() & ios_base::adjustfield;
size_t i = 0;
if (adjust == ios_base::internal) { for (; i < split; ++i) *s++ = text[i]; for (; pad > 0; --pad) *s++ = fill; }
else if (adjust != ios_base::left) for (; pad > 0; --pad) *s++ = fill;
for (; i < n; ++i) *s++ = text[i];
for (; pad > 0; --pad) *s++ = fill;
return s;
}
};





template <class charT, class InputIterator = istreambuf_iterator<charT> >
class num_get : public locale::facet, public __num_get_id<charT, InputIterator> {
public:
typedef charT char_type;
typedef InputIterator iter_type;
explicit num_get(size_t refs = 0) : locale::facet(refs) {}
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, bool& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, long& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned short& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned int& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned long& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, __cppparse_int64& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, __cppparse_uint64& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, float& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, double& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, long double& v) const { return do_get(in, end, f, err, v); }
iter_type get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, void*& v) const { return do_get(in, end, f, err, v); }

protected:
virtual ~num_get() {}


virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, bool& v) const
{
if (!(f.flags() & ios_base::boolalpha)) {
__cppparse_uint64 u = 0;
bool negative = false, badGrouping = false;
in = __integer(in, end, f, err, u, negative, badGrouping);
if (err & ios_base::failbit) return in;
if (u == 0) v = false;
else { v = true; if (u != 1 || negative) err |= ios_base::failbit; }
if (badGrouping) err |= ios_base::failbit;
return in;
}
const locale loc = f.getloc();
const numpunct<charT>& np = use_facet<numpunct<charT> >(loc);
const basic_string<charT> t = np.truename(), fl = np.falsename();
size_t k = 0;
bool canT = true, canF = true;
for (;; ++k) {
if ((canT && k == t.size()) || (canF && k == fl.size())) break;
if (in == end) { err |= ios_base::eofbit; break; }
const charT c = *in;
canT = canT && k < t.size() && char_traits<charT>::eq(t[k], c);
canF = canF && k < fl.size() && char_traits<charT>::eq(fl[k], c);
if (!canT && !canF) break;
++in;
}
if (canT && k == t.size()) v = true;
else if (canF && k == fl.size()) v = false;
else err |= ios_base::failbit;
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, long& v) const
{
__cppparse_int64 t = 0;
in = __put_signed(in, end, f, err, t, (-2147483647L - 1), 2147483647L);
v = static_cast<long>(t);
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned short& v) const
{
__cppparse_uint64 t = 0;
in = __put_unsigned(in, end, f, err, t, 0xffff);
v = static_cast<unsigned short>(t);
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned int& v) const
{
__cppparse_uint64 t = 0;
in = __put_unsigned(in, end, f, err, t, 0xffffffff);
v = static_cast<unsigned int>(t);
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, unsigned long& v) const
{
__cppparse_uint64 t = 0;
in = __put_unsigned(in, end, f, err, t, 0xffffffffUL);
v = static_cast<unsigned long>(t);
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, __cppparse_int64& v) const
{
return __put_signed(in, end, f, err, v, (-(static_cast<__cppparse_int64>((~static_cast<__cppparse_uint64>(0)) >> 1)) - 1), (static_cast<__cppparse_int64>((~static_cast<__cppparse_uint64>(0)) >> 1)));
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, __cppparse_uint64& v) const
{
return __put_unsigned(in, end, f, err, v, (~static_cast<__cppparse_uint64>(0)));
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, float& v) const
{
char buf[72];
in = __get_real(in, end, f, err, buf);
if (err & ios_base::failbit) { v = 0; return in; }
v = strtof(buf, 0);
if (v > 3.402823466e+38F || v < -3.402823466e+38F) { err |= ios_base::failbit; v = v > 0 ? 3.402823466e+38F : -3.402823466e+38F; }
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, double& v) const
{
char buf[72];
in = __get_real(in, end, f, err, buf);
if (err & ios_base::failbit) { v = 0; return in; }
v = strtod(buf, 0);
if (v > 1.7976931348623158e+308 || v < -1.7976931348623158e+308) { err |= ios_base::failbit; v = v > 0 ? 1.7976931348623158e+308 : -1.7976931348623158e+308; }
return in;
}
virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, long double& v) const
{
double d = 0;
in = do_get(in, end, f, err, d);
v = d;
return in;
}

virtual iter_type do_get(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, void*& v) const
{
const ios_base::fmtflags saved = f.flags();
f.setf(ios_base::hex, ios_base::basefield);
__cppparse_uint64 u = 0;
in = __put_unsigned(in, end, f, err, u, (~static_cast<__cppparse_uint64>(0)));
f.flags(saved);
if (!(err & ios_base::failbit)) v = reinterpret_cast<void*>(u);
return in;
}

private:

static char __atom(const ctype<charT>& ct, charT c)
{
const char n = ct.narrow(c, 0);
if ((n >= '0' && n <= '9') || (n >= 'a' && n <= 'f') || (n >= 'A' && n <= 'F') || n == 'x' || n == 'X' || n == '+' || n == '-') return n;
return 0;
}


iter_type __integer(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, __cppparse_uint64& u, bool& negative, bool& badGrouping) const
{
const locale loc = f.getloc();
const ctype<charT>& ct = use_facet<ctype<charT> >(loc);
const numpunct<charT>& np = use_facet<numpunct<charT> >(loc);
const string grouping = np.grouping();
const charT sep = np.thousands_sep();
const bool grouped = !grouping.empty() && grouping[0] > 0 && grouping[0] < 127;
const ios_base::fmtflags basefield = f.flags() & ios_base::basefield;
int base = basefield == ios_base::oct ? 8 : basefield == ios_base::hex ? 16 : basefield == 0 ? 0 : 10;
u = 0;
negative = false;
bool any = false, overflow = false;
char groups[64];
int groupCount = 0, inGroup = 0;
bool sepSeen = false, badGroup = false;
if (in != end) {
const char c = __atom(ct, *in);
if (c == '+' || c == '-') { negative = c == '-'; ++in; }
}

if (in != end && __atom(ct, *in) == '0' && base != 10) {
++in;
any = true;
if (in != end && (base == 16 || base == 0) && (__atom(ct, *in) == 'x' || __atom(ct, *in) == 'X')) { ++in; base = 16; any = false; }
else if (base == 0) base = 8;
}
if (base == 0) base = 10;
for (; in != end; ++in) {
const charT ch = *in;
if (grouped && char_traits<charT>::eq(ch, sep)) {
if (!any || inGroup == 0) { badGroup = true; }
if (groupCount < 64) groups[groupCount++] = static_cast<char>(inGroup);
inGroup = 0;
sepSeen = true;
continue;
}
const char c = __atom(ct, ch);
int d;
if (c >= '0' && c <= '9') d = c - '0';
else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
else break;
if (d >= base) break;
if (u > ((~static_cast<__cppparse_uint64>(0)) - static_cast<__cppparse_uint64>(d)) / static_cast<__cppparse_uint64>(base)) overflow = true;
else u = u * static_cast<__cppparse_uint64>(base) + static_cast<__cppparse_uint64>(d);
any = true;
++inGroup;
}
if (in == end) err |= ios_base::eofbit;
if (!any) { err |= ios_base::failbit; u = 0; return in; }
if (sepSeen) {


if (groupCount < 64) groups[groupCount++] = static_cast<char>(inGroup);
size_t gi = 0;
for (int i = groupCount - 1; i >= 0 && !badGroup; --i) {
const int want = grouping[gi];
if (i == 0) { if (groups[i] > want || groups[i] == 0) badGroup = true; }
else if (groups[i] != want) badGroup = true;
if (gi + 1 < grouping.size()) ++gi;
}
}
if (overflow) { err |= ios_base::failbit; u = (~static_cast<__cppparse_uint64>(0)); }
badGrouping = badGroup;
return in;
}
template <class T>
iter_type __put_signed(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, T& v, __cppparse_int64 low, __cppparse_int64 high) const
{
__cppparse_uint64 u = 0;
bool negative = false, badGrouping = false;
in = __integer(in, end, f, err, u, negative, badGrouping);
if (err & ios_base::failbit) { v = u == (~static_cast<__cppparse_uint64>(0)) ? static_cast<T>(negative ? low : high) : 0; return in; }
const __cppparse_uint64 limit = negative ? static_cast<__cppparse_uint64>(-(low + 1)) + 1 : static_cast<__cppparse_uint64>(high);
if (u > limit) { err |= ios_base::failbit; v = static_cast<T>(negative ? low : high); return in; }
v = negative ? static_cast<T>(-static_cast<__cppparse_int64>(u - 1) - 1) : static_cast<T>(u);
if (badGrouping) err |= ios_base::failbit;
return in;
}

template <class T>
iter_type __put_unsigned(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, T& v, __cppparse_uint64 high) const
{
__cppparse_uint64 u = 0;
bool negative = false, badGrouping = false;
in = __integer(in, end, f, err, u, negative, badGrouping);
if (err & ios_base::failbit) { v = u == (~static_cast<__cppparse_uint64>(0)) ? static_cast<T>(high) : 0; return in; }
if (u > high) { err |= ios_base::failbit; v = static_cast<T>(high); return in; }
v = negative ? static_cast<T>((high - u + 1) & high) : static_cast<T>(u);
if (badGrouping) err |= ios_base::failbit;
return in;
}



iter_type __get_real(iter_type in, iter_type end, ios_base& f, ios_base::iostate& err, char* buf) const
{
const locale loc = f.getloc();
const ctype<charT>& ct = use_facet<ctype<charT> >(loc);
const numpunct<charT>& np = use_facet<numpunct<charT> >(loc);
const charT point = np.decimal_point(), sep = np.thousands_sep();
const bool grouped = !np.grouping().empty();
size_t n = 0;
bool digits = false;
if (in != end) {
const char c = __atom(ct, *in);
if (c == '+' || c == '-') { buf[n++] = c; ++in; }
}
for (; in != end; ++in) {
const charT ch = *in;
if (grouped && digits && char_traits<charT>::eq(ch, sep)) continue;
const char c = ct.narrow(ch, 0);
if (c < '0' || c > '9') break;
if (n < 64) buf[n++] = c;
digits = true;
}
if (in != end && char_traits<charT>::eq(*in, point)) {
if (n < 64) buf[n++] = __c_locale_given() ? *localeconv()->decimal_point : '.';
for (++in; in != end; ++in) {
const char c = ct.narrow(*in, 0);
if (c < '0' || c > '9') break;
if (n < 64) buf[n++] = c;
digits = true;
}
}
if (digits && in != end) {
const char c = ct.narrow(*in, 0);
if (c == 'e' || c == 'E') {
if (n < 64) buf[n++] = c;
++in;
if (in != end) {
const char s = ct.narrow(*in, 0);
if (s == '+' || s == '-') { if (n < 64) buf[n++] = s; ++in; }
}
for (; in != end; ++in) {
const char d = ct.narrow(*in, 0);
if (d < '0' || d > '9') break;
if (n < 64) buf[n++] = d;
}
}
}
buf[n] = 0;
if (in == end) err |= ios_base::eofbit;
if (!digits) err |= ios_base::failbit;
return in;
}
};


template <class charT, class OutputIterator> struct __default_facet<num_put<charT, OutputIterator> > {
static const locale::facet* get() { static const locale::facet* const f = new num_put<charT, OutputIterator>(1); return f; }
};
template <class charT, class InputIterator> struct __default_facet<num_get<charT, InputIterator> > {
static const locale::facet* get() { static const locale::facet* const f = new num_get<charT, InputIterator>(1); return f; }
};






template <class charT, class traits, class V>
bool __num_put_call(basic_ostream<charT, traits>& os, const locale::facet* f, charT fill, V v)
{
return static_cast<const num_put<charT, ostreambuf_iterator<charT, traits> >*>(f)->put(ostreambuf_iterator<charT, traits>(os), os, fill, v).failed();
}
template <class charT, class traits, class V>
void __num_get_call(basic_istream<charT, traits>& is, ios_base::iostate& err, V& v)
{
use_facet<num_get<charT, istreambuf_iterator<charT, traits> > >(is.getloc()).get(istreambuf_iterator<charT, traits>(is), istreambuf_iterator<charT, traits>(), is, err, v);
}



template <class charT, class traits> struct __num_out {
template <class V> static bool put(basic_ostream<charT, traits>& os, const locale::facet* f, charT fill, V v) { return __num_put_call(os, f, fill, v); }
};
template <class charT, class traits> struct __num_in {
template <class V> static void get(basic_istream<charT, traits>& is, ios_base::iostate& err, V& v) { __num_get_call(is, err, v); }
};
}
namespace std {



template <int N> struct __no_argument {};
template <class charT> struct __ostream_arguments {
typedef __no_argument<1> narrow; typedef __no_argument<2> schar; typedef __no_argument<3> uchar;
};
template <> struct __ostream_arguments<char> {
typedef __no_argument<1> narrow; typedef signed char schar; typedef unsigned char uchar;
};
template <> struct __ostream_arguments<wchar_t> {
typedef char narrow; typedef __no_argument<2> schar; typedef __no_argument<3> uchar;
};

template <class charT, class traits = char_traits<charT> >
class basic_ostream : virtual public basic_ios<charT, traits> {
typedef typename __ostream_arguments<charT>::narrow __narrow;
typedef typename __ostream_arguments<charT>::schar __schar;
typedef typename __ostream_arguments<charT>::uchar __uchar;
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;

explicit basic_ostream(basic_streambuf<charT, traits>* sb) { this->init(sb); }
virtual ~basic_ostream() {}


class sentry {
public:
explicit sentry(basic_ostream& os) : m_os(os), m_ok(false)
{
if (os.good() && os.tie()) os.tie()->flush();
m_ok = os.good();
}
~sentry() { if ((m_os.flags() & ios_base::unitbuf) && !uncaught_exception()) m_os.flush(); }
operator bool() const { return m_ok; }
bool operator!() const { return !m_ok; }
private:
sentry(const sentry&);
sentry& operator=(const sentry&);
basic_ostream& m_os;
bool m_ok;
};

basic_ostream& operator<<(basic_ostream& (*pf)(basic_ostream&)) { return pf(*this); }
basic_ostream& operator<<(basic_ios<charT, traits>& (*pf)(basic_ios<charT, traits>&)) { pf(*this); return *this; }
basic_ostream& operator<<(ios_base& (*pf)(ios_base&)) { pf(*this); return *this; }



basic_ostream& operator<<(bool v)
{
if (this->m_numput) return __facet_put(v);
if (!(this->m_flags & ios_base::boolalpha)) return __put_signed(v ? 1 : 0);
const numpunct<charT>& np = use_facet<numpunct<charT> >(this->m_loc);
const basic_string<charT> s = v ? np.truename() : np.falsename();
return __write(s.data(), s.size());
}
basic_ostream& operator<<(short v)
{
const long l = (this->m_flags & (ios_base::hex | ios_base::oct)) ? static_cast<long>(static_cast<unsigned short>(v)) : static_cast<long>(v);
return this->m_numput ? __facet_put(l) : __put_signed(l);
}
basic_ostream& operator<<(unsigned short v) { return this->m_numput ? __facet_put(static_cast<unsigned long>(v)) : __put_unsigned(v); }
basic_ostream& operator<<(int v)
{
if (this->m_numput) return __facet_put(static_cast<long>(v));
return (this->m_flags & (ios_base::hex | ios_base::oct)) ? __put_unsigned(static_cast<unsigned>(v)) : __put_signed(v);
}
basic_ostream& operator<<(unsigned v) { return this->m_numput ? __facet_put(static_cast<unsigned long>(v)) : __put_unsigned(v); }
basic_ostream& operator<<(long v)
{
if (this->m_numput) return __facet_put(v);
return (this->m_flags & (ios_base::hex | ios_base::oct)) ? __put_unsigned(static_cast<unsigned long>(v)) : __put_signed(v);
}
basic_ostream& operator<<(unsigned long v) { return this->m_numput ? __facet_put(v) : __put_unsigned(v); }
basic_ostream& operator<<(__cppparse_int64 v)
{
if (this->m_numput) return __facet_put(v);
return (this->m_flags & (ios_base::hex | ios_base::oct)) ? __put_unsigned(static_cast<__cppparse_uint64>(v)) : __put_signed(v);
}
basic_ostream& operator<<(__cppparse_uint64 v) { return this->m_numput ? __facet_put(v) : __put_unsigned(v); }
basic_ostream& operator<<(float v) { return this->m_numput ? __facet_put(static_cast<double>(v)) : __floating(v); }
basic_ostream& operator<<(double v) { return this->m_numput ? __facet_put(v) : __floating(v); }
basic_ostream& operator<<(long double v) { return this->m_numput ? __facet_put(v) : __floating(static_cast<double>(v)); }
basic_ostream& operator<<(const void* p)
{
if (this->m_numput) return __facet_put(p);
char buf[16];
const char* s = __number_text::pointer(p, buf + 16);
return __number(s, 16, false);
}

basic_ostream& operator<<(basic_streambuf<charT, traits>* sb)
{
sentry ok(*this);
if (!ok) return *this;
if (!sb) { this->setstate(ios_base::badbit); return *this; }
basic_streambuf<charT, traits>* out = this->m_sb;
streamsize n = 0;
for (int_type c = sb->sgetc(); !traits::eq_int_type(c, traits::eof()); c = sb->sgetc()) {

const streamsize run = static_cast<streamsize>(sb->__gend - sb->__gnext);
if (run > 0) {
const streamsize put = out->sputn(sb->__gnext, run);
sb->__gnext += put;
n += put;
if (put < run) break;
continue;
}
if (traits::eq_int_type(out->sputc(traits::to_char_type(c)), traits::eof())) break;
++n;
sb->sbumpc();
}
if (n == 0) this->setstate(ios_base::failbit);
return *this;
}



basic_ostream& operator<<(charT c)
{
if (this->m_state == 0 && !this->m_tie && this->m_width == 0 && !(this->m_flags & ios_base::unitbuf)) {
basic_streambuf<charT, traits>* sb = this->m_sb;
if (sb->__pnext < sb->__pend) *sb->__pnext++ = c;
else if (traits::eq_int_type(sb->sputc(c), traits::eof())) this->setstate(ios_base::badbit);
return *this;
}
return padded(&c, 1, 0);
}
basic_ostream& operator<<(const charT* s) { return __write(s, __is_char_traits<traits>::value ? strlen(reinterpret_cast<const char*>(s)) : traits::length(s)); }
basic_ostream& operator<<(__narrow c) { char_type w = this->widen(static_cast<char>(c)); return padded(&w, 1, 0); }
basic_ostream& operator<<(const __narrow* s)
{
basic_string<charT, traits> w;
for (const char* t = reinterpret_cast<const char*>(s); *t; ++t) w.push_back(this->widen(*t));
return __write(w.data(), w.size());
}
basic_ostream& operator<<(__schar c) { char_type ch = static_cast<char_type>(c); return padded(&ch, 1, 0); }
basic_ostream& operator<<(__uchar c) { char_type ch = static_cast<char_type>(c); return padded(&ch, 1, 0); }
basic_ostream& operator<<(const __schar* s) { return __write(reinterpret_cast<const charT*>(s), traits::length(reinterpret_cast<const charT*>(s))); }
basic_ostream& operator<<(const __uchar* s) { return __write(reinterpret_cast<const charT*>(s), traits::length(reinterpret_cast<const charT*>(s))); }

template <class Allocator>
basic_ostream& operator<<(const basic_string<charT, traits, Allocator>& s) { return __write(s.data(), s.size()); }


basic_ostream& put(char_type c)
{
if (this->m_state == 0 && !this->m_tie && !(this->m_flags & ios_base::unitbuf)) {
basic_streambuf<charT, traits>* sb = this->m_sb;
if (sb->__pnext < sb->__pend) *sb->__pnext++ = c;
else if (traits::eq_int_type(sb->sputc(c), traits::eof())) this->setstate(ios_base::badbit);
return *this;
}
sentry ok(*this);
if (ok && traits::eq_int_type(this->m_sb->sputc(c), traits::eof())) this->setstate(ios_base::badbit);
return *this;
}
basic_ostream& write(const char_type* s, streamsize n)
{
if (this->m_state == 0 && !this->m_tie && !(this->m_flags & ios_base::unitbuf)) {
__out(s, static_cast<size_t>(n));
return *this;
}
sentry ok(*this);
if (ok && this->m_sb->sputn(s, n) != n) this->setstate(ios_base::badbit);
return *this;
}
basic_ostream& flush()
{
if (this->m_sb && this->m_sb->pubsync() == -1) this->setstate(ios_base::badbit);
return *this;
}

pos_type tellp() { return this->fail() ? pos_type(off_type(-1)) : this->rdbuf()->pubseekoff(0, ios_base::cur, ios_base::out); }
basic_ostream& seekp(pos_type pos)
{
if (!this->fail() && static_cast<off_type>(this->rdbuf()->pubseekpos(pos, ios_base::out)) == -1) this->setstate(ios_base::failbit);
return *this;
}
basic_ostream& seekp(off_type off, ios_base::seekdir dir)
{
if (!this->fail() && static_cast<off_type>(this->rdbuf()->pubseekoff(off, dir, ios_base::out)) == -1) this->setstate(ios_base::failbit);
return *this;
}

protected:
basic_ostream() {}

private:


void __out(const charT* s, size_t n)
{
basic_streambuf<charT, traits>* sb = this->m_sb;
if (reinterpret_cast<size_t>(sb->__pend) - reinterpret_cast<size_t>(sb->__pnext) >= n * sizeof(charT)) {
memcpy(sb->__pnext, s, n * sizeof(charT));
sb->__pnext += n;
} else if (static_cast<size_t>(sb->sputn(s, static_cast<streamsize>(n))) != n) this->setstate(ios_base::badbit);
}


basic_ostream& __write(const charT* s, size_t n)
{
if (this->m_state == 0 && !this->m_tie && this->m_width == 0 && !(this->m_flags & ios_base::unitbuf)) {
__out(s, n);
return *this;
}
return padded(s, n, 0);
}
void fillChars(size_t n)
{
charT buf[32];
for (int i = 0; i < 32; ++i) buf[i] = this->m_fill;
while (n > 0) { size_t k = n < 32 ? n : 32; __out(buf, k); n -= k; }
}


basic_ostream& padded(const charT* s, size_t n, size_t split)
{
sentry ok(*this);
if (!ok) return *this;
const size_t w = this->m_width > 0 ? static_cast<size_t>(this->m_width) : 0;
this->m_width = 0;
const ios_base::fmtflags adjust = this->m_flags & ios_base::adjustfield;
if (w <= n) __out(s, n);
else if (adjust == ios_base::left) { __out(s, n); fillChars(w - n); }
else if (adjust == ios_base::internal) { __out(s, split); fillChars(w - n); __out(s + split, n - split); }
else { fillChars(w - n); __out(s, n); }
return *this;
}


basic_ostream& __number(const char* s, size_t n, bool number)
{
if (sizeof(charT) == 1 && this->m_classic) {
const charT* t = reinterpret_cast<const charT*>(s);
if (this->m_state == 0 && !this->m_tie && this->m_width == 0 && !(this->m_flags & ios_base::unitbuf)) { __out(t, n); return *this; }
size_t split = n > 0 && (s[0] == '-' || s[0] == '+') ? 1 : 0;
if (n > split + 1 && s[split] == '0' && (s[split + 1] == 'x' || s[split + 1] == 'X')) split += 2;
return padded(t, n, split);
}
charT buf[800];
size_t split = 0;
const size_t k = __num_layout<charT>::make(s, n, number, this->m_classic ? 0 : this->m_ctype, this->m_decimal, this->m_thousands, this->m_grouping.c_str(), buf, split);
if (this->m_state == 0 && !this->m_tie && this->m_width == 0 && !(this->m_flags & ios_base::unitbuf)) { __out(buf, k); return *this; }
return padded(buf, k, split);
}
basic_ostream& __put_signed(__cppparse_int64 v)
{
char buf[72];
size_t n = 0;
const char* p = v < 0 ? __number_text::integer(static_cast<__cppparse_uint64>(-(v + 1)) + 1, true, true, this->m_flags, buf + 72, n)
: __number_text::integer(static_cast<__cppparse_uint64>(v), false, true, this->m_flags, buf + 72, n);
return __number(p, n, true);
}
basic_ostream& __put_unsigned(__cppparse_uint64 u)
{
char buf[72];
size_t n = 0;
const char* p = __number_text::integer(u, false, false, this->m_flags, buf + 72, n);
return __number(p, n, true);
}
basic_ostream& __floating(double v)
{
char buf[400];
const size_t n = __number_text::floating(v, this->m_flags, this->m_precision, buf);
return __number(buf, n, true);
}

template <class V> basic_ostream& __facet_put(V v)
{
sentry ok(*this);
if (ok && __num_out<charT, traits>::put(*this, this->m_numput, this->m_fill, v)) this->setstate(ios_base::badbit);
return *this;
}
};


template <class charT, class traits> basic_ostream<charT, traits>& endl(basic_ostream<charT, traits>& os) { os.put(os.widen('\n')); os.flush(); return os; }
template <class charT, class traits> basic_ostream<charT, traits>& ends(basic_ostream<charT, traits>& os) { os.put(charT()); return os; }
template <class charT, class traits> basic_ostream<charT, traits>& flush(basic_ostream<charT, traits>& os) { os.flush(); return os; }



bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, bool v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, long v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, unsigned long v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, __cppparse_int64 v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, __cppparse_uint64 v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, double v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, long double v);
bool __num_put_out(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, const void* v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, bool v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, long v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, unsigned long v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, __cppparse_int64 v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, __cppparse_uint64 v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, double v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, long double v);
bool __num_put_out(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, const void* v);

template <> struct __num_out<char, char_traits<char> > {
template <class V> static bool put(basic_ostream<char, char_traits<char> >& os, const locale::facet* f, char fill, V v) { return __num_put_out(os, f, fill, v); }
};
template <> struct __num_out<wchar_t, char_traits<wchar_t> > {
template <class V> static bool put(basic_ostream<wchar_t, char_traits<wchar_t> >& os, const locale::facet* f, wchar_t fill, V v) { return __num_put_out(os, f, fill, v); }
};

typedef basic_ostream<char, char_traits<char> > ostream;
typedef basic_ostream<wchar_t, char_traits<wchar_t> > wostream;
typedef basic_ios<char, char_traits<char> > ios;
typedef basic_ios<wchar_t, char_traits<wchar_t> > wios;

}
namespace std {


template <class charT> struct __istream_arguments { typedef __no_argument<4> schar; typedef __no_argument<5> uchar; };
template <> struct __istream_arguments<char> { typedef signed char schar; typedef unsigned char uchar; };

template <class charT, class traits = char_traits<charT> >
class basic_istream : virtual public basic_ios<charT, traits> {
typedef typename __istream_arguments<charT>::schar __schar;
typedef typename __istream_arguments<charT>::uchar __uchar;
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;

explicit basic_istream(basic_streambuf<charT, traits>* sb) : m_count(0) { this->init(sb); }
virtual ~basic_istream() {}


class sentry {
public:
explicit sentry(basic_istream& is, bool noskipws = false) : m_ok(is.__prepare(noskipws)) {}
operator bool() const { return m_ok; }
bool operator!() const { return !m_ok; }
private:
sentry(const sentry&);
sentry& operator=(const sentry&);
bool m_ok;
};

basic_istream& operator>>(basic_istream& (*pf)(basic_istream&)) { return pf(*this); }
basic_istream& operator>>(basic_ios<charT, traits>& (*pf)(basic_ios<charT, traits>&)) { pf(*this); return *this; }
basic_istream& operator>>(ios_base& (*pf)(ios_base&)) { pf(*this); return *this; }



basic_istream& operator>>(bool& v) { return __get(v); }
basic_istream& operator>>(short& v)
{
long t = 0;
if (!__prepare(false)) return *this;
ios_base::iostate err = ios_base::goodbit;
__num_in<charT, traits>::get(*this, err, t);
if (t < (-32768)) { err |= ios_base::failbit; v = (-32768); }
else if (t > 32767) { err |= ios_base::failbit; v = 32767; }
else v = static_cast<short>(t);
if (err) this->setstate(err);
return *this;
}
basic_istream& operator>>(unsigned short& v) { return __get(v); }
basic_istream& operator>>(int& v)
{
long t = 0;
if (!__prepare(false)) return *this;
ios_base::iostate err = ios_base::goodbit;
__num_in<charT, traits>::get(*this, err, t);
v = static_cast<int>(t);
if (err) this->setstate(err);
return *this;
}
basic_istream& operator>>(unsigned& v) { return __get(v); }
basic_istream& operator>>(long& v) { return __get(v); }
basic_istream& operator>>(unsigned long& v) { return __get(v); }
basic_istream& operator>>(__cppparse_int64& v) { return __get(v); }
basic_istream& operator>>(__cppparse_uint64& v) { return __get(v); }
basic_istream& operator>>(float& v) { return __get(v); }
basic_istream& operator>>(double& v) { return __get(v); }
basic_istream& operator>>(long double& v) { return __get(v); }
basic_istream& operator>>(void*& p) { return __get(p); }

basic_istream& operator>>(basic_streambuf<charT, traits>* sb)
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return *this;
if (!sb) { this->setstate(ios_base::failbit); return *this; }
basic_streambuf<charT, traits>* in = this->rdbuf();
int_type c = in->sgetc();
for (; !traits::eq_int_type(c, traits::eof()); c = in->snextc()) {
if (traits::eq_int_type(sb->sputc(traits::to_char_type(c)), traits::eof())) break;
++m_count;
}
if (traits::eq_int_type(c, traits::eof())) this->setstate(ios_base::eofbit);
if (m_count == 0) this->setstate(ios_base::failbit);
return *this;
}


basic_istream& operator>>(charT& c)
{
sentry ok(*this);
if (!ok) return *this;
int_type v = this->rdbuf()->sbumpc();
if (traits::eq_int_type(v, traits::eof())) this->setstate(ios_base::eofbit | ios_base::failbit);
else c = traits::to_char_type(v);
return *this;
}
basic_istream& operator>>(charT* s) { word(s); return *this; }
basic_istream& operator>>(__schar& c) { charT ch = charT(); *this >> ch; if (!this->fail()) c = static_cast<__schar>(ch); return *this; }
basic_istream& operator>>(__uchar& c) { charT ch = charT(); *this >> ch; if (!this->fail()) c = static_cast<__uchar>(ch); return *this; }
basic_istream& operator>>(__schar* s) { word(reinterpret_cast<charT*>(s)); return *this; }
basic_istream& operator>>(__uchar* s) { word(reinterpret_cast<charT*>(s)); return *this; }

template <class Allocator>
basic_istream& operator>>(basic_string<charT, traits, Allocator>& s)
{

if (!__prepare(false)) return *this;
s.clear();
const streamsize n = this->m_width > 0 ? this->m_width : static_cast<streamsize>(s.max_size());
this->m_width = 0;
basic_streambuf<charT, traits>* sb = this->m_sb;
const ctype<charT>& ct = *this->m_ctype;
const ctype_base::mask* tab = ct.__table();
streamsize k = 0;
while (k < n) {
charT* g = sb->__gnext;
charT* const e = sb->__gend;
if (g < e) {
charT* q = g;
charT* const stop = e - g > n - k ? g + (n - k) : e;
if (tab) while (q < stop && !(tab[static_cast<unsigned char>(*q)] & ctype_base::space)) ++q;
else while (q < stop && !ct.is(ctype_base::space, *q)) ++q;
s.append(g, static_cast<size_t>(q - g));
k += q - g;
sb->__gnext = q;
if (q < e) break;
continue;
}
const int_type c = sb->sgetc();
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
if (sb->__gnext < sb->__gend) continue;
if (ct.is(ctype_base::space, traits::to_char_type(c))) break;
s.push_back(traits::to_char_type(c));
++k;
sb->sbumpc();
}
if (k == 0) this->setstate(ios_base::failbit);
return *this;
}




bool __prepare(bool noskipws)
{
if (this->m_state != 0) { this->setstate(ios_base::failbit); return false; }
if (this->m_tie) this->m_tie->flush();
if (noskipws || !(this->m_flags & ios_base::skipws)) return this->m_state == 0;
basic_streambuf<charT, traits>* sb = this->m_sb;
const ctype<charT>& ct = *this->m_ctype;
const ctype_base::mask* tab = ct.__table();
for (;;) {
charT* g = sb->__gnext;
charT* const e = sb->__gend;
if (g < e) {
if (tab) while (g < e && (tab[static_cast<unsigned char>(*g)] & ctype_base::space)) ++g;
else while (g < e && ct.is(ctype_base::space, *g)) ++g;
sb->__gnext = g;
if (g < e) break;
continue;
}
const int_type c = sb->sgetc();
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::failbit | ios_base::eofbit); break; }
if (sb->__gnext < sb->__gend) continue;
if (!ct.is(ctype_base::space, traits::to_char_type(c))) break;
sb->sbumpc();
}
return this->m_state == 0;
}


streamsize gcount() const { return m_count; }
int_type get()
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return traits::eof();
int_type c = this->rdbuf()->sbumpc();
if (traits::eq_int_type(c, traits::eof())) this->setstate(ios_base::eofbit | ios_base::failbit);
else m_count = 1;
return c;
}
basic_istream& get(char_type& c) { int_type v = get(); if (!traits::eq_int_type(v, traits::eof())) c = traits::to_char_type(v); return *this; }
basic_istream& get(char_type* s, streamsize n) { return get(s, n, this->widen('\n')); }
basic_istream& get(char_type* s, streamsize n, char_type delim)
{
m_count = 0;
sentry ok(*this, true);
if (ok) {
basic_streambuf<charT, traits>* sb = this->rdbuf();
int_type c = sb->sgetc();
while (m_count + 1 < n) {
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
if (traits::eq(traits::to_char_type(c), delim)) break;
s[m_count++] = traits::to_char_type(c);
c = sb->snextc();
}
}
if (n > 0) s[m_count] = charT();
if (m_count == 0) this->setstate(ios_base::failbit);
return *this;
}
basic_istream& get(basic_streambuf<charT, traits>& sb) { return get(sb, this->widen('\n')); }
basic_istream& get(basic_streambuf<charT, traits>& sb, char_type delim)
{
m_count = 0;
sentry ok(*this, true);
if (ok) {
basic_streambuf<charT, traits>* in = this->rdbuf();
int_type c = in->sgetc();
for (;; c = in->snextc()) {
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
if (traits::eq(traits::to_char_type(c), delim)) break;
if (traits::eq_int_type(sb.sputc(traits::to_char_type(c)), traits::eof())) break;
++m_count;
}
}
if (m_count == 0) this->setstate(ios_base::failbit);
return *this;
}
basic_istream& getline(char_type* s, streamsize n) { return getline(s, n, this->widen('\n')); }
basic_istream& getline(char_type* s, streamsize n, char_type delim)
{
m_count = 0;
sentry ok(*this, true);
streamsize i = 0;
if (ok) {
basic_streambuf<charT, traits>* sb = this->rdbuf();
for (;;) {
int_type c = sb->sgetc();
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
if (traits::eq(traits::to_char_type(c), delim)) { sb->sbumpc(); ++m_count; break; }
if (i + 1 >= n) { this->setstate(ios_base::failbit); break; }
s[i++] = traits::to_char_type(c);
sb->sbumpc();
++m_count;
}
}
if (n > 0) s[i] = charT();
if (m_count == 0) this->setstate(ios_base::failbit);
return *this;
}

basic_istream& ignore() { return ignore(1, traits::eof()); }
basic_istream& ignore(streamsize n) { return ignore(n, traits::eof()); }
basic_istream& ignore(streamsize n, int_type delim)
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return *this;
basic_streambuf<charT, traits>* sb = this->rdbuf();
while (n == (static_cast<__cppparse_int64>((~static_cast<__cppparse_uint64>(0)) >> 1)) || m_count < n) {
int_type c = sb->sbumpc();
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
++m_count;
if (traits::eq_int_type(c, delim)) break;
}
return *this;
}
int_type peek()
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return traits::eof();
int_type c = this->rdbuf()->sgetc();
if (traits::eq_int_type(c, traits::eof())) this->setstate(ios_base::eofbit);
return c;
}
basic_istream& read(char_type* s, streamsize n)
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return *this;
m_count = this->rdbuf()->sgetn(s, n);
if (m_count != n) this->setstate(ios_base::eofbit | ios_base::failbit);
return *this;
}
streamsize readsome(char_type* s, streamsize n)
{
m_count = 0;
sentry ok(*this, true);
if (!ok) return 0;
streamsize avail = this->rdbuf()->in_avail();
if (avail == -1) { this->setstate(ios_base::eofbit); return 0; }
if (avail > 0) m_count = this->rdbuf()->sgetn(s, avail < n ? avail : n);
return m_count;
}
basic_istream& putback(char_type c)
{
m_count = 0;
this->clear(this->rdstate() & ~ios_base::eofbit);
sentry ok(*this, true);
if (ok && traits::eq_int_type(this->rdbuf()->sputbackc(c), traits::eof())) this->setstate(ios_base::badbit);
return *this;
}
basic_istream& unget()
{
m_count = 0;
this->clear(this->rdstate() & ~ios_base::eofbit);
sentry ok(*this, true);
if (ok && traits::eq_int_type(this->rdbuf()->sungetc(), traits::eof())) this->setstate(ios_base::badbit);
return *this;
}
int sync()
{
if (!this->rdbuf()) return -1;
if (this->rdbuf()->pubsync() == -1) { this->setstate(ios_base::badbit); return -1; }
return 0;
}
pos_type tellg() { return this->fail() ? pos_type(off_type(-1)) : this->rdbuf()->pubseekoff(0, ios_base::cur, ios_base::in); }
basic_istream& seekg(pos_type pos)
{
this->clear(this->rdstate() & ~ios_base::eofbit);
if (!this->fail() && static_cast<off_type>(this->rdbuf()->pubseekpos(pos, ios_base::in)) == -1) this->setstate(ios_base::failbit);
return *this;
}
basic_istream& seekg(off_type off, ios_base::seekdir dir)
{
this->clear(this->rdstate() & ~ios_base::eofbit);
if (!this->fail() && static_cast<off_type>(this->rdbuf()->pubseekoff(off, dir, ios_base::in)) == -1) this->setstate(ios_base::failbit);
return *this;
}

protected:
basic_istream() : m_count(0) {}

private:

void word(charT* s)
{
sentry ok(*this);
if (!ok) { *s = charT(); return; }
streamsize n = this->width() > 0 ? this->width() - 1 : (static_cast<__cppparse_int64>((~static_cast<__cppparse_uint64>(0)) >> 1));
this->width(0);
basic_streambuf<charT, traits>* sb = this->rdbuf();
const ctype<charT>& ct = this->__ctype();
int_type c = sb->sgetc();
streamsize k = 0;
for (; k < n; ++k, c = sb->snextc()) {
if (traits::eq_int_type(c, traits::eof())) { this->setstate(ios_base::eofbit); break; }
if (ct.is(ctype_base::space, traits::to_char_type(c))) break;
s[k] = traits::to_char_type(c);
}
s[k] = charT();
if (k == 0) this->setstate(ios_base::failbit);
}

template <class V> basic_istream& __get(V& v)
{
if (!__prepare(false)) return *this;
ios_base::iostate err = ios_base::goodbit;
__num_in<charT, traits>::get(*this, err, v);
if (err) this->setstate(err);
return *this;
}

streamsize m_count;
};


template <class charT, class traits = char_traits<charT> >
class basic_iostream : public basic_istream<charT, traits>, public basic_ostream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
explicit basic_iostream(basic_streambuf<charT, traits>* sb) : basic_istream<charT, traits>(sb) {}
virtual ~basic_iostream() {}
};


template <class charT, class traits> basic_istream<charT, traits>& ws(basic_istream<charT, traits>& is)
{
basic_streambuf<charT, traits>* sb = is.rdbuf();
const ctype<charT>& ct = is.__ctype();
typename traits::int_type c = sb->sgetc();
while (!traits::eq_int_type(c, traits::eof()) && ct.is(ctype_base::space, traits::to_char_type(c))) c = sb->snextc();
if (traits::eq_int_type(c, traits::eof())) is.setstate(ios_base::eofbit);
return is;
}




template <class charT, class traits, class Allocator>
basic_istream<charT, traits>& __getline(basic_istream<charT, traits>& is, basic_string<charT, traits, Allocator>& s, charT delim)
{
if (!is.__prepare(true)) return is;
s.clear();
basic_streambuf<charT, traits>* sb = is.rdbuf();
size_t k = 0;
for (;;) {
charT* g = sb->__gnext;
charT* const e = sb->__gend;
if (g < e) {
const charT* d = traits::find(g, static_cast<size_t>(e - g), delim);
const charT* stop = d ? d : e;
s.append(g, static_cast<size_t>(stop - g));
k += static_cast<size_t>(stop - g);
if (d) { sb->__gnext = const_cast<charT*>(d) + 1; ++k; break; }
sb->__gnext = e;
if (traits::eq_int_type(sb->sgetc(), traits::eof())) { is.setstate(ios_base::eofbit); break; }
continue;
}
typename traits::int_type c = sb->sbumpc();
if (traits::eq_int_type(c, traits::eof())) { is.setstate(ios_base::eofbit); break; }
++k;
if (traits::eq(traits::to_char_type(c), delim)) break;
if (s.size() == s.max_size()) { is.setstate(ios_base::failbit); break; }
s.push_back(traits::to_char_type(c));
}
if (k == 0) is.setstate(ios_base::failbit);
return is;
}
template <class charT, class traits, class Allocator>
basic_istream<charT, traits>& getline(basic_istream<charT, traits>& is, basic_string<charT, traits, Allocator>& s, charT delim) { return __getline(is, s, delim); }
template <class charT, class traits, class Allocator>
basic_istream<charT, traits>& getline(basic_istream<charT, traits>& is, basic_string<charT, traits, Allocator>& s) { return __getline(is, s, is.widen('\n')); }



void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, bool& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, long& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, unsigned short& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, unsigned int& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, unsigned long& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, __cppparse_int64& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, __cppparse_uint64& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, float& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, double& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, long double& v);
void __num_get_in(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, void*& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, bool& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, long& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, unsigned short& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, unsigned int& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, unsigned long& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, __cppparse_int64& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, __cppparse_uint64& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, float& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, double& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, long double& v);
void __num_get_in(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, void*& v);

template <> struct __num_in<char, char_traits<char> > {
template <class V> static void get(basic_istream<char, char_traits<char> >& is, ios_base::iostate& err, V& v) { __num_get_in(is, err, v); }
};
template <> struct __num_in<wchar_t, char_traits<wchar_t> > {
template <class V> static void get(basic_istream<wchar_t, char_traits<wchar_t> >& is, ios_base::iostate& err, V& v) { __num_get_in(is, err, v); }
};

typedef basic_istream<char, char_traits<char> > istream;
typedef basic_istream<wchar_t, char_traits<wchar_t> > wistream;
typedef basic_iostream<char, char_traits<char> > iostream;
typedef basic_iostream<wchar_t, char_traits<wchar_t> > wiostream;

inline istream& getline(istream& is, string& s, char delim) { return __getline(is, s, delim); }
inline istream& getline(istream& is, string& s) { return __getline(is, s, is.widen('\n')); }
inline wistream& getline(wistream& is, wstring& s, wchar_t delim) { return __getline(is, s, delim); }
inline wistream& getline(wistream& is, wstring& s) { return __getline(is, s, is.widen('\n')); }

}
namespace std {

template <class Container>
class back_insert_iterator {
public:
typedef output_iterator_tag iterator_category;
typedef void value_type; typedef void difference_type; typedef void pointer; typedef void reference;
typedef Container container_type;
explicit back_insert_iterator(Container& c) : m_c(&c) {}
back_insert_iterator& operator=(const typename Container::value_type& v) { m_c->push_back(v); return *this; }
back_insert_iterator& operator*() { return *this; }
back_insert_iterator& operator++() { return *this; }
back_insert_iterator operator++(int) { return *this; }
private:
Container* m_c;
};
template <class Container> back_insert_iterator<Container> back_inserter(Container& c) { return back_insert_iterator<Container>(c); }

template <class Container>
class front_insert_iterator {
public:
typedef output_iterator_tag iterator_category;
typedef void value_type; typedef void difference_type; typedef void pointer; typedef void reference;
typedef Container container_type;
explicit front_insert_iterator(Container& c) : m_c(&c) {}
front_insert_iterator& operator=(const typename Container::value_type& v) { m_c->push_front(v); return *this; }
front_insert_iterator& operator*() { return *this; }
front_insert_iterator& operator++() { return *this; }
front_insert_iterator operator++(int) { return *this; }
private:
Container* m_c;
};
template <class Container> front_insert_iterator<Container> front_inserter(Container& c) { return front_insert_iterator<Container>(c); }

template <class Container>
class insert_iterator {
public:
typedef output_iterator_tag iterator_category;
typedef void value_type; typedef void difference_type; typedef void pointer; typedef void reference;
typedef Container container_type;
insert_iterator(Container& c, typename Container::iterator pos) : m_c(&c), m_pos(pos) {}
insert_iterator& operator=(const typename Container::value_type& v) { m_pos = m_c->insert(m_pos, v); ++m_pos; return *this; }
insert_iterator& operator*() { return *this; }
insert_iterator& operator++() { return *this; }
insert_iterator operator++(int) { return *this; }
private:
Container* m_c;
typename Container::iterator m_pos;
};
template <class Container> insert_iterator<Container> inserter(Container& c, typename Container::iterator pos) { return insert_iterator<Container>(c, pos); }


template <class T, class charT = char, class traits = char_traits<charT> >
class ostream_iterator {
public:
typedef output_iterator_tag iterator_category;
typedef void value_type; typedef void difference_type; typedef void pointer; typedef void reference;
typedef charT char_type;
typedef traits traits_type;
typedef basic_ostream<charT, traits> ostream_type;
ostream_iterator(ostream_type& out) : m_out(&out), m_delim(0) {}
ostream_iterator(ostream_type& out, const charT* delim) : m_out(&out), m_delim(delim) {}
ostream_iterator& operator=(const T& v) { *m_out << v; if (m_delim) *m_out << m_delim; return *this; }
ostream_iterator& operator*() { return *this; }
ostream_iterator& operator++() { return *this; }
ostream_iterator& operator++(int) { return *this; }
private:
ostream_type* m_out;
const charT* m_delim;
};


template <class T, class charT = char, class traits = char_traits<charT>, class Distance = ptrdiff_t>
class istream_iterator {
public:
typedef input_iterator_tag iterator_category;
typedef T value_type;
typedef Distance difference_type;
typedef const T* pointer;
typedef const T& reference;
typedef charT char_type;
typedef traits traits_type;
typedef basic_istream<charT, traits> istream_type;
istream_iterator() : m_in(0), m_value() {}
istream_iterator(istream_type& in) : m_in(&in), m_value() { read(); }
const T& operator*() const { return m_value; }
const T* operator->() const { return &m_value; }
istream_iterator& operator++() { read(); return *this; }
istream_iterator operator++(int) { istream_iterator t(*this); read(); return t; }
bool equal(const istream_iterator& o) const { return m_in == o.m_in; }
private:
void read() { if (m_in && !(*m_in >> m_value)) m_in = 0; }
istream_type* m_in;
T m_value;
};
template <class T, class charT, class traits, class Distance>
bool operator==(const istream_iterator<T, charT, traits, Distance>& a, const istream_iterator<T, charT, traits, Distance>& b) { return a.equal(b); }
template <class T, class charT, class traits, class Distance>
bool operator!=(const istream_iterator<T, charT, traits, Distance>& a, const istream_iterator<T, charT, traits, Distance>& b) { return !a.equal(b); }



}
namespace std {

template <class T> const T& min(const T& a, const T& b) { return b < a ? b : a; }
template <class T> const T& max(const T& a, const T& b) { return a < b ? b : a; }
template <class T, class C> const T& min(const T& a, const T& b, C cmp) { return cmp(b, a) ? b : a; }
template <class T, class C> const T& max(const T& a, const T& b, C cmp) { return cmp(a, b) ? b : a; }


template <class It, class F>
F for_each(It first, It last, F f) { for (; first != last; ++first) f(*first); return f; }

template <class It, class V>
It find(It first, It last, const V& value) { for (; first != last; ++first) if (*first == value) return first; return last; }

template <class It, class P>
It find_if(It first, It last, P pred) { for (; first != last; ++first) if (pred(*first)) return first; return last; }

template <class It1, class It2>
It1 find_end(It1 first1, It1 last1, It2 first2, It2 last2)
{
if (first2 == last2) return last1;
It1 result = last1;
for (;;) { It1 hit = search(first1, last1, first2, last2); if (hit == last1) return result; result = hit; first1 = hit; ++first1; }
}

template <class It1, class It2>
It1 find_first_of(It1 first1, It1 last1, It2 first2, It2 last2)
{
for (; first1 != last1; ++first1) for (It2 k = first2; k != last2; ++k) if (*first1 == *k) return first1;
return last1;
}

template <class It>
It adjacent_find(It first, It last)
{
if (first == last) return last;
It next = first;
for (++next; next != last; ++first, ++next) if (*first == *next) return first;
return last;
}

template <class It, class V>
typename iterator_traits<It>::difference_type count(It first, It last, const V& value)
{
typename iterator_traits<It>::difference_type n = 0;
for (; first != last; ++first) if (*first == value) ++n;
return n;
}

template <class It, class P>
typename iterator_traits<It>::difference_type count_if(It first, It last, P pred)
{
typename iterator_traits<It>::difference_type n = 0;
for (; first != last; ++first) if (pred(*first)) ++n;
return n;
}

template <class It1, class It2>
pair<It1, It2> mismatch(It1 first1, It1 last1, It2 first2)
{
for (; first1 != last1 && *first1 == *first2; ++first1, ++first2) {}
return pair<It1, It2>(first1, first2);
}

template <class It1, class It2>
bool equal(It1 first1, It1 last1, It2 first2)
{
for (; first1 != last1; ++first1, ++first2) if (!(*first1 == *first2)) return false;
return true;
}

template <class It1, class It2, class P>
bool equal(It1 first1, It1 last1, It2 first2, P pred)
{
for (; first1 != last1; ++first1, ++first2) if (!pred(*first1, *first2)) return false;
return true;
}

template <class It1, class It2>
It1 search(It1 first1, It1 last1, It2 first2, It2 last2)
{
if (first2 == last2) return first1;
for (; first1 != last1; ++first1) {
It1 a = first1; It2 b = first2;
for (; a != last1 && b != last2 && *a == *b; ++a, ++b) {}
if (b == last2) return first1;
}
return last1;
}

template <class It, class N, class V>
It search_n(It first, It last, N n, const V& value)
{
if (n <= 0) return first;
for (; first != last; ++first) {
It a = first; N k = 0;
for (; a != last && k < n && *a == value; ++a, ++k) {}
if (k == n) return first;
}
return last;
}


template <class It, class Out>
Out copy(It first, It last, Out out) { for (; first != last; ++first, ++out) *out = *first; return out; }

template <class It, class Out>
Out copy_backward(It first, It last, Out out) { while (first != last) { --last; --out; *out = *last; } return out; }

template <class T>
void iter_swap(T a, T b) { typename iterator_traits<T>::value_type t(*a); *a = *b; *b = t; }

template <class It1, class It2>
It2 swap_ranges(It1 first1, It1 last1, It2 first2) { for (; first1 != last1; ++first1, ++first2) iter_swap(first1, first2); return first2; }

template <class It, class Out, class Op>
Out transform(It first, It last, Out out, Op op) { for (; first != last; ++first, ++out) *out = op(*first); return out; }

template <class It1, class It2, class Out, class Op>
Out transform(It1 first1, It1 last1, It2 first2, Out out, Op op) { for (; first1 != last1; ++first1, ++first2, ++out) *out = op(*first1, *first2); return out; }

template <class It, class V>
void replace(It first, It last, const V& old, const V& value) { for (; first != last; ++first) if (*first == old) *first = value; }

template <class It, class P, class V>
void replace_if(It first, It last, P pred, const V& value) { for (; first != last; ++first) if (pred(*first)) *first = value; }

template <class It, class Out, class V>
Out replace_copy(It first, It last, Out out, const V& old, const V& value) { for (; first != last; ++first, ++out) *out = (*first == old) ? value : *first; return out; }

template <class It, class V>
void fill(It first, It last, const V& value) { for (; first != last; ++first) *first = value; }

template <class It, class N, class V>
It fill_n(It first, N n, const V& value) { for (; n > 0; --n, ++first) *first = value; return first; }

template <class It, class G>
void generate(It first, It last, G gen) { for (; first != last; ++first) *first = gen(); }

template <class It, class N, class G>
It generate_n(It first, N n, G gen) { for (; n > 0; --n, ++first) *first = gen(); return first; }

template <class It, class V>
It remove(It first, It last, const V& value)
{
It out = first;
for (; first != last; ++first) if (!(*first == value)) { if (out != first) *out = *first; ++out; }
return out;
}

template <class It, class P>
It remove_if(It first, It last, P pred)
{
It out = first;
for (; first != last; ++first) if (!pred(*first)) { if (out != first) *out = *first; ++out; }
return out;
}

template <class It, class Out, class V>
Out remove_copy(It first, It last, Out out, const V& value) { for (; first != last; ++first) if (!(*first == value)) { *out = *first; ++out; } return out; }

template <class It, class Out, class P>
Out remove_copy_if(It first, It last, Out out, P pred) { for (; first != last; ++first) if (!pred(*first)) { *out = *first; ++out; } return out; }

template <class It>
It unique(It first, It last)
{
if (first == last) return last;
It out = first;
for (++first; first != last; ++first) if (!(*out == *first)) { ++out; if (out != first) *out = *first; }
return ++out;
}

template <class It, class P>
It unique(It first, It last, P pred)
{
if (first == last) return last;
It out = first;
for (++first; first != last; ++first) if (!pred(*out, *first)) { ++out; if (out != first) *out = *first; }
return ++out;
}

template <class It, class Out>
Out unique_copy(It first, It last, Out out)
{
if (first == last) return out;
typename iterator_traits<It>::value_type prev = *first;
*out = prev; ++out;
for (++first; first != last; ++first) if (!(prev == *first)) { prev = *first; *out = prev; ++out; }
return out;
}

template <class It>
void __reverse(It first, It last, bidirectional_iterator_tag) { while (first != last) { --last; if (first == last) return; iter_swap(first, last); ++first; } }
template <class It>
void __reverse(It first, It last, random_access_iterator_tag) { while (first < last) { --last; iter_swap(first, last); ++first; } }
template <class It>
void reverse(It first, It last) { __reverse(first, last, typename iterator_traits<It>::iterator_category()); }

template <class It, class Out>
Out reverse_copy(It first, It last, Out out) { while (first != last) { --last; *out = *last; ++out; } return out; }

template <class It>
void rotate(It first, It middle, It last)
{
if (first == middle || middle == last) return;
reverse(first, middle);
reverse(middle, last);
reverse(first, last);
}

template <class It, class Out>
Out rotate_copy(It first, It middle, It last, Out out) { return copy(first, middle, copy(middle, last, out)); }

template <class It>
void random_shuffle(It first, It last)
{
if (first == last) return;
for (It i = first + 1; i != last; ++i) iter_swap(i, first + rand() % ((i - first) + 1));
}

template <class It, class R>
void random_shuffle(It first, It last, R& random)
{
if (first == last) return;
for (It i = first + 1; i != last; ++i) iter_swap(i, first + random((i - first) + 1));
}

template <class It, class P>
It partition(It first, It last, P pred)
{
for (;;) {
while (first != last && pred(*first)) ++first;
if (first == last) return first;
--last;
while (first != last && !pred(*last)) --last;
if (first == last) return first;
iter_swap(first, last);
++first;
}
}

template <class It, class P>
It stable_partition(It first, It last, P pred)
{

It out = first;
for (; first != last; ++first)
if (pred(*first)) { if (out != first) { typename iterator_traits<It>::value_type v(*first); It k = first; while (k != out) { It p = k; --p; *k = *p; k = p; } *out = v; } ++out; }
return out;
}


template <class It, class C>
void __insertion_sort(It first, It last, C cmp)
{
if (first == last) return;
for (It i = first + 1; i != last; ++i) {
typename iterator_traits<It>::value_type v(*i);
It j = i;
while (j != first && cmp(v, *(j - 1))) { *j = *(j - 1); --j; }
*j = v;
}
}

template <class It, class C>
void __quick_sort(It first, It last, C cmp, int depth)
{
while (last - first > 16) {
if (depth == 0) { __insertion_sort(first, last, cmp); return; }
--depth;
It mid = first + (last - first) / 2;
if (cmp(*mid, *first)) iter_swap(mid, first);
if (cmp(*(last - 1), *mid)) { iter_swap(last - 1, mid); if (cmp(*mid, *first)) iter_swap(mid, first); }
typename iterator_traits<It>::value_type pivot(*mid);
It i = first;
It j = last - 1;
for (;;) {
while (cmp(*i, pivot)) ++i;
while (cmp(pivot, *j)) --j;
if (i >= j) break;
iter_swap(i, j);
++i; --j;
}
__quick_sort(first, j + 1, cmp, depth);
first = j + 1;
}
__insertion_sort(first, last, cmp);
}

template <class It, class C>
void sort(It first, It last, C cmp)
{
int depth = 0;
for (ptrdiff_t n = last - first; n > 1; n /= 2) depth += 2;
__quick_sort(first, last, cmp, depth);
}

template <class It>
void sort(It first, It last) { sort(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void __merge(It first, It mid, It last, typename iterator_traits<It>::value_type* buffer, C cmp)
{
typedef typename iterator_traits<It>::value_type T;
It a = first;
It b = mid;
size_t n = 0;
while (a < mid && b < last) {
if (cmp(*b, *a)) { new (buffer + n) T(*b); ++b; }
else { new (buffer + n) T(*a); ++a; }
++n;
}
while (a < mid) { new (buffer + n) T(*a); ++a; ++n; }
while (b < last) { new (buffer + n) T(*b); ++b; ++n; }
for (size_t i = 0; i < n; ++i) { *first = buffer[i]; ++first; buffer[i].~T(); }
}

template <class It, class C>
void __merge_sort(It first, It last, typename iterator_traits<It>::value_type* buffer, C cmp)
{
if (last - first <= 16) { __insertion_sort(first, last, cmp); return; }
It mid = first + (last - first) / 2;
__merge_sort(first, mid, buffer, cmp);
__merge_sort(mid, last, buffer, cmp);
__merge(first, mid, last, buffer, cmp);
}

template <class It, class C>
void stable_sort(It first, It last, C cmp)
{
typedef typename iterator_traits<It>::value_type T;
if (last - first <= 16) { __insertion_sort(first, last, cmp); return; }
T* buffer = static_cast<T*>(malloc(sizeof(T) * static_cast<size_t>(last - first)));
__merge_sort(first, last, buffer, cmp);
free(buffer);
}

template <class It>
void stable_sort(It first, It last) { stable_sort(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void partial_sort(It first, It middle, It last, C cmp)
{
make_heap(first, middle, cmp);
for (It i = middle; i < last; ++i) if (cmp(*i, *first)) { iter_swap(i, first); __adjust_heap(first, 0, middle - first, cmp); }
sort_heap(first, middle, cmp);
}

template <class It>
void partial_sort(It first, It middle, It last) { partial_sort(first, middle, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void nth_element(It first, It nth, It last, C cmp)
{
while (last - first > 3) {
It mid = first + (last - first) / 2;
if (cmp(*mid, *first)) iter_swap(mid, first);
if (cmp(*(last - 1), *mid)) { iter_swap(last - 1, mid); if (cmp(*mid, *first)) iter_swap(mid, first); }
typename iterator_traits<It>::value_type pivot(*mid);
It i = first; It j = last - 1;
for (;;) { while (cmp(*i, pivot)) ++i; while (cmp(pivot, *j)) --j; if (i >= j) break; iter_swap(i, j); ++i; --j; }
if (nth <= j) last = j + 1; else first = j + 1;
}
__insertion_sort(first, last, cmp);
}

template <class It>
void nth_element(It first, It nth, It last) { nth_element(first, nth, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class V, class C>
It lower_bound(It first, It last, const V& value, C cmp)
{
typename iterator_traits<It>::difference_type n = distance(first, last);
while (n > 0) {
typename iterator_traits<It>::difference_type half = n / 2;
It mid = first; advance(mid, half);
if (cmp(*mid, value)) { first = mid; ++first; n -= half + 1; } else n = half;
}
return first;
}

template <class It, class V>
It lower_bound(It first, It last, const V& value) { return lower_bound(first, last, value, less<V>()); }

template <class It, class V, class C>
It upper_bound(It first, It last, const V& value, C cmp)
{
typename iterator_traits<It>::difference_type n = distance(first, last);
while (n > 0) {
typename iterator_traits<It>::difference_type half = n / 2;
It mid = first; advance(mid, half);
if (cmp(value, *mid)) n = half; else { first = mid; ++first; n -= half + 1; }
}
return first;
}

template <class It, class V>
It upper_bound(It first, It last, const V& value) { return upper_bound(first, last, value, less<V>()); }

template <class It, class V, class C>
pair<It, It> equal_range(It first, It last, const V& value, C cmp) { return pair<It, It>(lower_bound(first, last, value, cmp), upper_bound(first, last, value, cmp)); }

template <class It, class V>
pair<It, It> equal_range(It first, It last, const V& value) { return equal_range(first, last, value, less<V>()); }

template <class It, class V, class C>
bool binary_search(It first, It last, const V& value, C cmp) { It i = lower_bound(first, last, value, cmp); return i != last && !cmp(value, *i); }

template <class It, class V>
bool binary_search(It first, It last, const V& value) { return binary_search(first, last, value, less<V>()); }

template <class It1, class It2, class Out, class C>
Out merge(It1 first1, It1 last1, It2 first2, It2 last2, Out out, C cmp)
{
while (first1 != last1 && first2 != last2) {
if (cmp(*first2, *first1)) { *out = *first2; ++first2; } else { *out = *first1; ++first1; }
++out;
}
return copy(first2, last2, copy(first1, last1, out));
}

template <class It1, class It2, class Out>
Out merge(It1 first1, It1 last1, It2 first2, It2 last2, Out out) { return merge(first1, last1, first2, last2, out, less<typename iterator_traits<It1>::value_type>()); }

template <class It, class C>
void inplace_merge(It first, It middle, It last, C cmp)
{
typedef typename iterator_traits<It>::value_type T;
if (first == middle || middle == last) return;
T* buffer = static_cast<T*>(malloc(sizeof(T) * static_cast<size_t>(last - first)));
__merge(first, middle, last, buffer, cmp);
free(buffer);
}

template <class It>
void inplace_merge(It first, It middle, It last) { inplace_merge(first, middle, last, less<typename iterator_traits<It>::value_type>()); }

template <class It1, class It2, class C>
bool includes(It1 first1, It1 last1, It2 first2, It2 last2, C cmp)
{
for (; first2 != last2; ++first1) {
if (first1 == last1 || cmp(*first2, *first1)) return false;
if (!cmp(*first1, *first2)) ++first2;
}
return true;
}

template <class It1, class It2>
bool includes(It1 first1, It1 last1, It2 first2, It2 last2) { return includes(first1, last1, first2, last2, less<typename iterator_traits<It1>::value_type>()); }

template <class It1, class It2, class Out, class C>
Out set_union(It1 first1, It1 last1, It2 first2, It2 last2, Out out, C cmp)
{
while (first1 != last1 && first2 != last2) {
if (cmp(*first1, *first2)) { *out = *first1; ++first1; }
else if (cmp(*first2, *first1)) { *out = *first2; ++first2; }
else { *out = *first1; ++first1; ++first2; }
++out;
}
return copy(first2, last2, copy(first1, last1, out));
}

template <class It1, class It2, class Out>
Out set_union(It1 first1, It1 last1, It2 first2, It2 last2, Out out) { return set_union(first1, last1, first2, last2, out, less<typename iterator_traits<It1>::value_type>()); }

template <class It1, class It2, class Out, class C>
Out set_intersection(It1 first1, It1 last1, It2 first2, It2 last2, Out out, C cmp)
{
while (first1 != last1 && first2 != last2) {
if (cmp(*first1, *first2)) ++first1;
else if (cmp(*first2, *first1)) ++first2;
else { *out = *first1; ++out; ++first1; ++first2; }
}
return out;
}

template <class It1, class It2, class Out>
Out set_intersection(It1 first1, It1 last1, It2 first2, It2 last2, Out out) { return set_intersection(first1, last1, first2, last2, out, less<typename iterator_traits<It1>::value_type>()); }

template <class It1, class It2, class Out, class C>
Out set_difference(It1 first1, It1 last1, It2 first2, It2 last2, Out out, C cmp)
{
while (first1 != last1 && first2 != last2) {
if (cmp(*first1, *first2)) { *out = *first1; ++out; ++first1; }
else if (cmp(*first2, *first1)) ++first2;
else { ++first1; ++first2; }
}
return copy(first1, last1, out);
}

template <class It1, class It2, class Out>
Out set_difference(It1 first1, It1 last1, It2 first2, It2 last2, Out out) { return set_difference(first1, last1, first2, last2, out, less<typename iterator_traits<It1>::value_type>()); }

template <class It1, class It2, class Out, class C>
Out set_symmetric_difference(It1 first1, It1 last1, It2 first2, It2 last2, Out out, C cmp)
{
while (first1 != last1 && first2 != last2) {
if (cmp(*first1, *first2)) { *out = *first1; ++out; ++first1; }
else if (cmp(*first2, *first1)) { *out = *first2; ++out; ++first2; }
else { ++first1; ++first2; }
}
return copy(first2, last2, copy(first1, last1, out));
}

template <class It1, class It2, class Out>
Out set_symmetric_difference(It1 first1, It1 last1, It2 first2, It2 last2, Out out) { return set_symmetric_difference(first1, last1, first2, last2, out, less<typename iterator_traits<It1>::value_type>()); }


template <class It, class D, class C>
void __adjust_heap(It first, D hole, D n, C cmp)
{
typename iterator_traits<It>::value_type v(*(first + hole));
D child = 2 * hole + 1;
while (child < n) {
if (child + 1 < n && cmp(*(first + child), *(first + child + 1))) ++child;
if (!cmp(v, *(first + child))) break;
*(first + hole) = *(first + child);
hole = child;
child = 2 * hole + 1;
}
*(first + hole) = v;
}

template <class It, class C>
void push_heap(It first, It last, C cmp)
{
typedef typename iterator_traits<It>::difference_type D;
D hole = (last - first) - 1;
typename iterator_traits<It>::value_type v(*(first + hole));
while (hole > 0) {
D parent = (hole - 1) / 2;
if (!cmp(*(first + parent), v)) break;
*(first + hole) = *(first + parent);
hole = parent;
}
*(first + hole) = v;
}

template <class It>
void push_heap(It first, It last) { push_heap(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void pop_heap(It first, It last, C cmp)
{
typedef typename iterator_traits<It>::difference_type D;
if (last - first < 2) return;
--last;
iter_swap(first, last);
__adjust_heap(first, D(0), D(last - first), cmp);
}

template <class It>
void pop_heap(It first, It last) { pop_heap(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void make_heap(It first, It last, C cmp)
{
typedef typename iterator_traits<It>::difference_type D;
D n = last - first;
if (n < 2) return;
for (D hole = n / 2; hole > 0;) { --hole; __adjust_heap(first, hole, n, cmp); }
}

template <class It>
void make_heap(It first, It last) { make_heap(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
void sort_heap(It first, It last, C cmp) { while (last - first > 1) { pop_heap(first, last, cmp); --last; } }

template <class It>
void sort_heap(It first, It last) { sort_heap(first, last, less<typename iterator_traits<It>::value_type>()); }


template <class It, class C>
It min_element(It first, It last, C cmp) { if (first == last) return last; It best = first; for (++first; first != last; ++first) if (cmp(*first, *best)) best = first; return best; }

template <class It>
It min_element(It first, It last) { return min_element(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
It max_element(It first, It last, C cmp) { if (first == last) return last; It best = first; for (++first; first != last; ++first) if (cmp(*best, *first)) best = first; return best; }

template <class It>
It max_element(It first, It last) { return max_element(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It1, class It2, class C>
bool lexicographical_compare(It1 first1, It1 last1, It2 first2, It2 last2, C cmp)
{
for (; first1 != last1 && first2 != last2; ++first1, ++first2) { if (cmp(*first1, *first2)) return true; if (cmp(*first2, *first1)) return false; }
return first1 == last1 && first2 != last2;
}

template <class It1, class It2>
bool lexicographical_compare(It1 first1, It1 last1, It2 first2, It2 last2) { return lexicographical_compare(first1, last1, first2, last2, less<typename iterator_traits<It1>::value_type>()); }


template <class It, class C>
bool next_permutation(It first, It last, C cmp)
{
if (first == last) return false;
It i = last; --i;
if (i == first) return false;
for (;;) {
It i1 = i; --i;
if (cmp(*i, *i1)) {
It j = last; --j;
while (!cmp(*i, *j)) --j;
iter_swap(i, j);
reverse(i1, last);
return true;
}
if (i == first) { reverse(first, last); return false; }
}
}

template <class It>
bool next_permutation(It first, It last) { return next_permutation(first, last, less<typename iterator_traits<It>::value_type>()); }

template <class It, class C>
bool prev_permutation(It first, It last, C cmp)
{
if (first == last) return false;
It i = last; --i;
if (i == first) return false;
for (;;) {
It i1 = i; --i;
if (cmp(*i1, *i)) {
It j = last; --j;
while (!cmp(*j, *i)) --j;
iter_swap(i, j);
reverse(i1, last);
return true;
}
if (i == first) { reverse(first, last); return false; }
}
}

template <class It>
bool prev_permutation(It first, It last) { return prev_permutation(first, last, less<typename iterator_traits<It>::value_type>()); }

}
namespace std {

template <class K, class V>
struct __first_of {
const K& operator()(const pair<const K, V>& v) const { return v.first; }
};

template <class K, class V, class C = less<K> >
class map {
public:
typedef K key_type;
typedef V mapped_type;
typedef pair<const K, V> value_type;
typedef size_t size_type;
typedef C key_compare;
typedef __tree<K, pair<const K, V>, __first_of<K, V>, C> tree_type;
typedef typename tree_type::iterator iterator;
typedef typename tree_type::iterator const_iterator;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<iterator> const_reverse_iterator;

map() {}
map(const map& o) : m_tree(o.m_tree) {}
template <class It> map(It first, It last) { for (; first != last; ++first) m_tree.insert(*first); }
map& operator=(const map& o) { m_tree = o.m_tree; return *this; }

size_t size() const { return m_tree.size(); }
bool empty() const { return m_tree.empty(); }
void clear() { m_tree.clear(); }
iterator begin() const { return m_tree.begin(); }
iterator end() const { return m_tree.end(); }
reverse_iterator rbegin() const { return reverse_iterator(end()); }
reverse_iterator rend() const { return reverse_iterator(begin()); }
void swap(map& o) { m_tree.swap(o.m_tree); }

iterator find(const K& k) const { return m_tree.find(k); }
size_t count(const K& k) const { return m_tree.count(k); }
iterator lower_bound(const K& k) const { return m_tree.lower_bound(k); }
iterator upper_bound(const K& k) const { return m_tree.upper_bound(k); }
pair<iterator, iterator> equal_range(const K& k) const { return pair<iterator, iterator>(lower_bound(k), upper_bound(k)); }

pair<iterator, bool> insert(const value_type& v) { return m_tree.insert(v); }
iterator insert(iterator, const value_type& v) { return m_tree.insert(v).first; }
template <class It> void insert(It first, It last) { for (; first != last; ++first) m_tree.insert(*first); }
void erase(iterator at) { m_tree.erase(at); }
size_t erase(const K& k) { return m_tree.erase(k); }
void erase(iterator first, iterator last) { m_tree.erase(first, last); }

V& operator[](const K& k)
{
iterator it = m_tree.find(k);
if (it == end()) it = m_tree.insert(value_type(k, V())).first;
return it->second;
}

private:
tree_type m_tree;
};

template <class K, class V, class C>
void swap(map<K, V, C>& a, map<K, V, C>& b) { a.swap(b); }

template <class K, class V, class C = less<K> >
class multimap {
public:
typedef K key_type;
typedef V mapped_type;
typedef pair<const K, V> value_type;
typedef size_t size_type;
typedef C key_compare;
typedef __tree<K, pair<const K, V>, __first_of<K, V>, C> tree_type;
typedef typename tree_type::iterator iterator;
typedef typename tree_type::iterator const_iterator;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<iterator> const_reverse_iterator;

multimap() {}
multimap(const multimap& o) : m_tree(o.m_tree) {}
template <class It> multimap(It first, It last) { for (; first != last; ++first) m_tree.insertEqual(*first); }
multimap& operator=(const multimap& o) { m_tree = o.m_tree; return *this; }

size_t size() const { return m_tree.size(); }
bool empty() const { return m_tree.empty(); }
void clear() { m_tree.clear(); }
iterator begin() const { return m_tree.begin(); }
iterator end() const { return m_tree.end(); }
reverse_iterator rbegin() const { return reverse_iterator(end()); }
reverse_iterator rend() const { return reverse_iterator(begin()); }
void swap(multimap& o) { m_tree.swap(o.m_tree); }

iterator find(const K& k) const { return m_tree.find(k); }
size_t count(const K& k) const { return m_tree.countEqual(k); }
iterator lower_bound(const K& k) const { return m_tree.lower_bound(k); }
iterator upper_bound(const K& k) const { return m_tree.upper_bound(k); }
pair<iterator, iterator> equal_range(const K& k) const { return pair<iterator, iterator>(lower_bound(k), upper_bound(k)); }

iterator insert(const value_type& v) { return m_tree.insertEqual(v); }
iterator insert(iterator, const value_type& v) { return m_tree.insertEqual(v); }
template <class It> void insert(It first, It last) { for (; first != last; ++first) m_tree.insertEqual(*first); }
void erase(iterator at) { m_tree.erase(at); }
size_t erase(const K& k) { return m_tree.eraseEqual(k); }
void erase(iterator first, iterator last) { m_tree.erase(first, last); }

private:
tree_type m_tree;
};

template <class K, class V, class C>
void swap(multimap<K, V, C>& a, multimap<K, V, C>& b) { a.swap(b); }

}
namespace cppparse {

class CodeBase {
public:
CodeBase();
~CodeBase();

void setFollowIncludes(bool follow) { m_followIncludes = follow; }
void setThreads(int threads) { m_threads = threads < 1 ? 1 : threads; }


void excludeFolder(const std::string& path);
int threads() const { return m_threads; }
long parseMilliseconds() const { return m_parseMs; }


bool addInput(const std::string& path);

bool addFiles(const std::vector<std::string>& paths);



void link();


void checkHealth();
void addFindings(const std::vector<Finding>& more);
const std::vector<Finding>& findings() const { return m_findings; }
const SourceFile* fileByPath(const std::string& path) const;

const std::vector<SourceFile*>& files() const { return m_files; }
const std::vector<ProjectInfo>& projects() const { return m_projects; }
const std::vector<SolutionInfo>& solutions() const { return m_solutions; }
const std::vector<ClassInfo*>& classes() const { return m_classes; }
const std::vector<std::string>& messages() const { return m_messages; }
const std::vector<std::string>& inputs() const { return m_inputs; }

std::string title() const;
std::string baseDirectory() const;
std::string displayPath(const std::string& abs) const;

ClassInfo* findClass(const std::string& scope, const std::string& name) const;

private:
CodeBase(const CodeBase&);
CodeBase& operator=(const CodeBase&);

bool loadSolution(const std::string& path);
bool loadFolder(const std::string& path);
bool loadProject(const std::string& path, const std::string& solutionDir);
SourceFile* loadFile(const std::string& absPath, const std::string& origin, const std::string& project,
const std::vector<std::string>& includeDirs);

void loadFiles(const std::vector<std::string>& absPaths, const std::string& origin, const std::string& project,
const std::vector<std::string>& includeDirs);
SourceFile* registerFile(SourceFile* f, const std::string& absPath, const std::string& origin, const std::string& project);
void resolveIncludes(SourceFile* f, const std::vector<std::string>& includeDirs, const std::string& project,
std::vector<std::string>* discovered);
void indexClasses();
void linkBases();
void linkFunctions();
void linkVariables();
void linkAssociations();
void collectTypeNames(const std::string& type, std::vector<std::string>& out) const;

bool m_followIncludes;
int m_threads;
long m_parseMs;
std::vector<std::string> m_inputs;
std::vector<std::string> m_excluded;
std::vector<SourceFile*> m_files;
std::vector<ProjectInfo> m_projects;
std::vector<SolutionInfo> m_solutions;
std::vector<ClassInfo*> m_classes;
std::vector<std::string> m_messages;
std::vector<Finding> m_findings;
std::map<std::string, SourceFile*> m_byPath;
std::map<std::string, ClassInfo*> m_byQualified;
std::map<std::string, std::vector<ClassInfo*> > m_bySimple;
};

}
namespace cppparse {

struct ParallelJob {
virtual ~ParallelJob() {}
virtual void run(size_t index) = 0;
};

int hardwareThreads();
void runParallel(ParallelJob& job, size_t count, int threads);
long millisecondsNow();
double millisecondsPrecise();


class Mutex {
public:
Mutex();
~Mutex();
void lock();
void unlock();
private:
Mutex(const Mutex&);
Mutex& operator=(const Mutex&);
void* m_impl;
};



Mutex& semanticMutex();

class Lock {
public:
explicit Lock(Mutex& m) : m_m(m) { m_m.lock(); }
~Lock() { m_m.unlock(); }
private:
Lock(const Lock&);
Lock& operator=(const Lock&);
Mutex& m_m;
};

}
namespace cppparse {

class Instantiator;

struct Type {
enum Kind { Void, Bool, Char, Short, Int, Long, LongLong, Float, Double,
Pointer, Reference, Array, Class, Enum, Function, Unknown, Null };
Kind kind;
bool isConst;
bool isUnsigned;
const Type* inner;
int count;
const ClassInfo* cls;
std::string name;

Type();
bool isIntegral() const { return (kind >= Bool && kind <= LongLong) || kind == Enum; }
bool isFloating() const { return kind == Float || kind == Double; }
bool isArithmetic() const { return isIntegral() || isFloating(); }
bool isPointer() const { return kind == Pointer || kind == Null || kind == Function; }
bool isScalar() const { return isArithmetic() || isPointer() || kind == Unknown; }
bool isClass() const { return kind == Class; }
bool isUnknown() const { return kind == Unknown; }
bool isVoid() const { return kind == Void; }
int rank() const;
int builtinSize() const;
std::string str() const;
std::string key() const;
};

class TypeTable {
public:
explicit TypeTable(const CodeBase& cb);
~TypeTable();

const Type* builtin(Type::Kind k, bool isUnsigned = false, bool isConst = false);
const Type* voidType() { return builtin(Type::Void); }
const Type* boolType() { return builtin(Type::Bool); }
const Type* intType() { return builtin(Type::Int); }
const Type* doubleType() { return builtin(Type::Double); }
const Type* nullType();
const Type* pointer(const Type* to, bool isConst = false);
const Type* reference(const Type* to);
const Type* array(const Type* elem, int count);
const Type* classType(const ClassInfo* cls, bool isConst = false);
const Type* enumType(const std::string& name, bool isConst = false);
const Type* unknown(const std::string& name, bool isConst = false);
const Type* function(const Type* ret);
const Type* withConst(const Type* t, bool c);
const Type* unref(const Type* t) const { return t && t->kind == Type::Reference ? t->inner : t; }
const Type* decay(const Type* t);
const Type* charPtr() { return pointer(builtin(Type::Char, false, true)); }


const Type* parse(const std::string& text, const std::string& scope, const ClassInfo* owner);
bool isTypeName(const std::string& name, const std::string& scope, const ClassInfo* owner);
void addTypedef(const std::string& name, const std::string& target) { Lock l(semanticMutex()); m_typedefs[name] = target; }
void setInstantiator(Instantiator* inst) { m_instantiator = inst; }
Instantiator* instantiator() const { return m_instantiator; }
void addEnumerator(const std::string& name, const std::string& enumName, long value) { Lock l(semanticMutex()); m_enumerators[name] = std::make_pair(enumName, value); }
bool isEnumName(const std::string& name) const { return m_enums.count(name) != 0; }


bool findEnumerator(const std::string& name, const ClassInfo* owner, std::string& enumName, long& value) const;

private:
const Type* intern(const Type& t);
void indexTypedefsAndEnums();

const CodeBase& m_cb;
std::map<std::string, Type*> m_types;
std::map<std::string, std::string> m_typedefs;
std::map<std::string, std::string> m_enums;
std::map<std::string, std::pair<std::string, long> > m_enumerators;
int m_depth;
Instantiator* m_instantiator;
};

}
namespace std {

template <class charT, class traits = char_traits<charT>, class Allocator = allocator<charT> >
class basic_stringbuf : public basic_streambuf<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
typedef basic_string<charT, traits, Allocator> string_type;

explicit basic_stringbuf(ios_base::openmode which = ios_base::in | ios_base::out) : m_mode(which), m_high(0), m_out(0) { __setup(0, 0); }
explicit basic_stringbuf(const string_type& s, ios_base::openmode which = ios_base::in | ios_base::out) : m_str(s), m_mode(which), m_high(s.size()), m_out(0)
{
__setup(0, (m_mode & (ios_base::app | ios_base::ate)) ? m_high : 0);
}
virtual ~basic_stringbuf() {}

string_type str() const { return string_type(m_str.data(), __high()); }
void str(const string_type& s)
{
m_str = s;
m_high = m_str.size();
__setup(0, (m_mode & (ios_base::app | ios_base::ate)) ? m_high : 0);
}

protected:

virtual int_type underflow()
{
if (!(m_mode & ios_base::in)) return traits::eof();
if (this->__gnext < this->__gend) return traits::to_int_type(*this->__gnext);
const size_t high = __high();
m_high = high;
this->__gend = this->__gbeg + high;
if (this->__gnext < this->__gend) return traits::to_int_type(*this->__gnext);
return traits::eof();
}
virtual int_type pbackfail(int_type c)
{
if (!(m_mode & ios_base::in) || this->__gnext == this->__gbeg) return traits::eof();
if (traits::eq_int_type(c, traits::eof())) { --this->__gnext; return traits::not_eof(c); }
if (!traits::eq(traits::to_char_type(c), this->__gnext[-1]) && !(m_mode & ios_base::out)) return traits::eof();
*--this->__gnext = traits::to_char_type(c);
return c;
}

virtual int_type overflow(int_type c)
{
if (traits::eq_int_type(c, traits::eof())) return traits::not_eof(c);
if (!(m_mode & ios_base::out)) return traits::eof();
const char_type ch = traits::to_char_type(c);
if (m_mode & ios_base::app) { __append(&ch, 1); return c; }
__room(1);
*this->__pnext++ = ch;
return c;
}
virtual streamsize xsputn(const char_type* s, streamsize n)
{
if (!(m_mode & ios_base::out) || n <= 0) return 0;
if (m_mode & ios_base::app) { __append(s, static_cast<size_t>(n)); return n; }
if (reinterpret_cast<size_t>(this->__pend) - reinterpret_cast<size_t>(this->__pnext) < static_cast<size_t>(n) * sizeof(char_type)) __room(static_cast<size_t>(n));
memcpy(this->__pnext, s, static_cast<size_t>(n) * sizeof(char_type));
this->__pnext += n;
return n;
}
virtual streamsize showmanyc()
{
if (!(m_mode & ios_base::in)) return -1;
const size_t high = __high();
const size_t at = static_cast<size_t>(this->__gnext - this->__gbeg);
return at < high ? static_cast<streamsize>(high - at) : -1;
}
virtual pos_type seekoff(off_type off, ios_base::seekdir way, ios_base::openmode which)
{
const bool in = (which & ios_base::in) != 0 && (m_mode & ios_base::in) != 0;
const bool out = (which & ios_base::out) != 0 && (m_mode & ios_base::out) != 0;
if ((!in && !out) || (in && out && way == ios_base::cur)) return pos_type(off_type(-1));
const size_t high = __high();
m_high = high;
off_type base = 0;
if (way == ios_base::end) base = static_cast<off_type>(high);
else if (way == ios_base::cur) base = in ? static_cast<off_type>(this->__gnext - this->__gbeg) : static_cast<off_type>(__outPos());
const off_type to = base + off;
if (to < 0 || to > static_cast<off_type>(high)) return pos_type(off_type(-1));
if (in) { this->__gnext = this->__gbeg + to; this->__gend = this->__gbeg + high; }
if (out) {
if (this->__pbeg) this->__pnext = this->__pbeg + to;
else m_out = static_cast<size_t>(to);
}
return pos_type(to);
}
virtual pos_type seekpos(pos_type sp, ios_base::openmode which) { return seekoff(off_type(sp), ios_base::beg, which); }

private:
string_type m_str;
ios_base::openmode m_mode;
size_t m_high;
size_t m_out;

basic_stringbuf(const basic_stringbuf&);
basic_stringbuf& operator=(const basic_stringbuf&);


static size_t __count(const char_type* from, const char_type* to)
{
const size_t bytes = reinterpret_cast<size_t>(to) - reinterpret_cast<size_t>(from);
return sizeof(char_type) == 1 ? bytes : bytes / sizeof(char_type);
}
size_t __high() const
{
if (!this->__pnext) return m_high;
const size_t p = __count(this->__pbeg, this->__pnext);
return p > m_high ? p : m_high;
}
size_t __outPos() const { return this->__pbeg ? __count(this->__pbeg, this->__pnext) : m_out; }

void __setup(size_t in, size_t out)
{
if ((m_mode & ios_base::out) && !(m_mode & ios_base::app)) {
char_type* b = const_cast<char_type*>(m_str.data());
this->__pbeg = b;
this->__pnext = b + out;
this->__pend = b + m_str.capacity();
} else {
this->__pbeg = this->__pnext = this->__pend = 0;
m_out = out;
}
if (m_mode & ios_base::in) {
char_type* b = const_cast<char_type*>(m_str.data());
this->__gbeg = b;
this->__gnext = b + in;
this->__gend = b + m_high;
} else this->__gbeg = this->__gnext = this->__gend = 0;
}

void __room(size_t n)
{
const size_t high = __high();
const size_t out = static_cast<size_t>(this->__pnext - this->__pbeg);
const size_t in = static_cast<size_t>(this->__gnext - this->__gbeg);
m_high = high;
size_t want = m_str.capacity() * 2;
if (want < out + n) want = out + n;
m_str.__set_size(high);
m_str.reserve(want);
__setup(in, out);
}

void __append(const char_type* s, size_t n)
{
const size_t in = static_cast<size_t>(this->__gnext - this->__gbeg);
m_str.append(s, n);
m_high = m_str.size();
__setup(in, m_high);
}
};


template <class charT, class traits = char_traits<charT>, class Allocator = allocator<charT> >
class basic_istringstream : public basic_istream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
typedef basic_string<charT, traits, Allocator> string_type;
explicit basic_istringstream(ios_base::openmode which = ios_base::in) : basic_istream<charT, traits>(&m_sb), m_sb(which | ios_base::in) {}
explicit basic_istringstream(const string_type& s, ios_base::openmode which = ios_base::in) : basic_istream<charT, traits>(&m_sb), m_sb(s, which | ios_base::in) {}
virtual ~basic_istringstream() {}
basic_stringbuf<charT, traits, Allocator>* rdbuf() const { return const_cast<basic_stringbuf<charT, traits, Allocator>*>(&m_sb); }
string_type str() const { return m_sb.str(); }
void str(const string_type& s) { m_sb.str(s); this->clear(); }
private:
basic_stringbuf<charT, traits, Allocator> m_sb;
};

template <class charT, class traits = char_traits<charT>, class Allocator = allocator<charT> >
class basic_ostringstream : public basic_ostream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
typedef basic_string<charT, traits, Allocator> string_type;
explicit basic_ostringstream(ios_base::openmode which = ios_base::out) : basic_ostream<charT, traits>(&m_sb), m_sb(which | ios_base::out) {}
explicit basic_ostringstream(const string_type& s, ios_base::openmode which = ios_base::out) : basic_ostream<charT, traits>(&m_sb), m_sb(s, which | ios_base::out) {}
virtual ~basic_ostringstream() {}
basic_stringbuf<charT, traits, Allocator>* rdbuf() const { return const_cast<basic_stringbuf<charT, traits, Allocator>*>(&m_sb); }
string_type str() const { return m_sb.str(); }
void str(const string_type& s) { m_sb.str(s); }
private:
basic_stringbuf<charT, traits, Allocator> m_sb;
};

template <class charT, class traits = char_traits<charT>, class Allocator = allocator<charT> >
class basic_stringstream : public basic_iostream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
typedef basic_string<charT, traits, Allocator> string_type;
explicit basic_stringstream(ios_base::openmode which = ios_base::out | ios_base::in) : basic_iostream<charT, traits>(&m_sb), m_sb(which) {}
explicit basic_stringstream(const string_type& s, ios_base::openmode which = ios_base::out | ios_base::in) : basic_iostream<charT, traits>(&m_sb), m_sb(s, which) {}
virtual ~basic_stringstream() {}
basic_stringbuf<charT, traits, Allocator>* rdbuf() const { return const_cast<basic_stringbuf<charT, traits, Allocator>*>(&m_sb); }
string_type str() const { return m_sb.str(); }
void str(const string_type& s) { m_sb.str(s); }
private:
basic_stringbuf<charT, traits, Allocator> m_sb;
};

typedef basic_stringbuf<char, char_traits<char>, allocator<char> > stringbuf;
typedef basic_stringbuf<wchar_t, char_traits<wchar_t>, allocator<wchar_t> > wstringbuf;
typedef basic_istringstream<char, char_traits<char>, allocator<char> > istringstream;
typedef basic_istringstream<wchar_t, char_traits<wchar_t>, allocator<wchar_t> > wistringstream;
typedef basic_ostringstream<char, char_traits<char>, allocator<char> > ostringstream;
typedef basic_ostringstream<wchar_t, char_traits<wchar_t>, allocator<wchar_t> > wostringstream;
typedef basic_stringstream<char, char_traits<char>, allocator<char> > stringstream;
typedef basic_stringstream<wchar_t, char_traits<wchar_t>, allocator<wchar_t> > wstringstream;

}
namespace std {

template <class charT, class traits = char_traits<charT> >
class basic_filebuf : public basic_streambuf<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;

basic_filebuf() : m_file(0), m_own(false), m_mode(0), m_buf(0) {}
virtual ~basic_filebuf() { close(); }
bool is_open() const { return m_file != 0; }
basic_filebuf* open(const char* name, ios_base::openmode mode)
{
if (m_file) return 0;
const char* how = __fopen_mode(mode & ~ios_base::ate);
if (!how) return 0;
m_file = fopen(name, how);
if (!m_file) return 0;
m_own = true;
m_mode = mode;
if ((mode & ios_base::ate) && _fseeki64(m_file, 0, 2) != 0) { close(); return 0; }

const bool outOnly = (mode & (ios_base::out | ios_base::app)) != 0 && !(mode & ios_base::in);
const bool binaryIn = (mode & ios_base::in) && !(mode & (ios_base::out | ios_base::app)) && (mode & ios_base::binary);
if (sizeof(charT) == 1 && (outOnly || binaryIn)) {
m_buf = static_cast<char_type*>(malloc(__bufSize * sizeof(char_type)));
if (m_buf && outOnly) this->setp(m_buf, m_buf + __bufSize);
}
return this;
}
basic_filebuf* close()
{
if (!m_file) return 0;
bool ok = __flush();
if (fflush(m_file) != 0) ok = false;
if (m_own && fclose(m_file) != 0) ok = false;
m_file = 0;
m_own = false;
free(m_buf);
m_buf = 0;
this->setp(0, 0);
this->setg(0, 0, 0);
return ok ? this : 0;
}

explicit basic_filebuf(FILE* f) : m_file(f), m_own(false), m_mode(ios_base::in | ios_base::out), m_buf(0) {}

protected:

virtual int_type underflow()
{
if (!m_file) return traits::eof();
if (this->__gnext < this->__gend) return traits::to_int_type(*this->__gnext);
if (m_buf && !this->__pbeg) {
const size_t n = fread(m_buf, sizeof(char_type), __bufSize, m_file);
if (n == 0) { this->setg(0, 0, 0); return traits::eof(); }
this->setg(m_buf, m_buf, m_buf + n);
return traits::to_int_type(*m_buf);
}
int c = fgetc(m_file);
if (c == (-1)) return traits::eof();
ungetc(c, m_file);
return traits::to_int_type(static_cast<char_type>(static_cast<unsigned char>(c)));
}
virtual int_type uflow()
{
if (!m_file) return traits::eof();
if (m_buf && !this->__pbeg) {
if (traits::eq_int_type(underflow(), traits::eof())) return traits::eof();
return traits::to_int_type(*this->__gnext++);
}
int c = fgetc(m_file);
return c == (-1) ? traits::eof() : traits::to_int_type(static_cast<char_type>(static_cast<unsigned char>(c)));
}

virtual streamsize xsgetn(char_type* s, streamsize n)
{
if (!m_file || n <= 0) return 0;
streamsize done = 0;
if (this->__gnext < this->__gend) {
streamsize k = static_cast<streamsize>(this->__gend - this->__gnext);
if (k > n) k = n;
memcpy(s, this->__gnext, static_cast<size_t>(k) * sizeof(char_type));
this->__gnext += k;
done = k;
}
if (done < n && sizeof(charT) == 1 && (m_buf || !(m_mode & ios_base::out))) {

done += static_cast<streamsize>(fread(s + done, 1, static_cast<size_t>(n - done), m_file));
return done;
}
while (done < n) {
int_type c = uflow();
if (traits::eq_int_type(c, traits::eof())) break;
s[done++] = traits::to_char_type(c);
}
return done;
}
virtual int_type pbackfail(int_type c)
{
if (!m_file || traits::eq_int_type(c, traits::eof())) return traits::eof();
if (this->__gbeg < this->__gnext && traits::eq(traits::to_char_type(c), this->__gnext[-1])) { --this->__gnext; return c; }
if (m_buf) return traits::eof();
unsigned long v = static_cast<unsigned long>(traits::to_int_type(traits::to_char_type(c)));
return v < 256 && ungetc(static_cast<int>(v), m_file) != (-1) ? c : traits::eof();
}

virtual int_type overflow(int_type c)
{
if (!m_file) return traits::eof();
if (this->__pbeg) {
if (!__flush()) return traits::eof();
if (traits::eq_int_type(c, traits::eof())) return traits::not_eof(c);
*this->__pnext++ = traits::to_char_type(c);
return c;
}
if (traits::eq_int_type(c, traits::eof())) return traits::not_eof(c);
unsigned long v = static_cast<unsigned long>(traits::to_int_type(traits::to_char_type(c)));
if (v > 255 || fputc(static_cast<int>(v), m_file) == (-1)) return traits::eof();
return c;
}
virtual streamsize xsputn(const char_type* s, streamsize n)
{
if (!m_file || n <= 0) return 0;
if (this->__pbeg) {
if (reinterpret_cast<size_t>(this->__pend) - reinterpret_cast<size_t>(this->__pnext) >= static_cast<size_t>(n) * sizeof(char_type)) {
memcpy(this->__pnext, s, static_cast<size_t>(n) * sizeof(char_type));
this->__pnext += n;
return n;
}
if (!__flush()) return 0;
if (n < __bufSize) {
memcpy(this->__pnext, s, static_cast<size_t>(n) * sizeof(char_type));
this->__pnext += n;
return n;
}
}

if (sizeof(charT) == 1) return static_cast<streamsize>(fwrite(s, 1, static_cast<size_t>(n), m_file));
char buf[256];
streamsize done = 0;
while (done < n) {
size_t k = 0;
while (k < sizeof buf && done + static_cast<streamsize>(k) < n) {
unsigned long v = static_cast<unsigned long>(traits::to_int_type(s[done + k]));
if (v > 255) break;
buf[k++] = static_cast<char>(v);
}
size_t w = k ? fwrite(buf, 1, k, m_file) : 0;
done += static_cast<streamsize>(w);
if (w < k || k == 0) break;
}
return done;
}
virtual int sync() { return m_file && (!__flush() || fflush(m_file) != 0) ? -1 : 0; }


virtual pos_type seekoff(off_type off, ios_base::seekdir way, ios_base::openmode)
{
if (!m_file || !__flush()) return pos_type(off_type(-1));
const off_type ahead = static_cast<off_type>(this->__gend - this->__gnext);
if (way == ios_base::cur && off == 0) {
const __cppparse_int64 at = _ftelli64(m_file);
return at < 0 ? pos_type(off_type(-1)) : pos_type(static_cast<off_type>(at) - ahead);
}
if (way == ios_base::cur) off -= ahead;
this->setg(0, 0, 0);
if (_fseeki64(m_file, off, way == ios_base::beg ? 0 : way == ios_base::end ? 2 : 1) != 0) return pos_type(off_type(-1));
const __cppparse_int64 at = _ftelli64(m_file);
return at < 0 ? pos_type(off_type(-1)) : pos_type(static_cast<off_type>(at));
}
virtual pos_type seekpos(pos_type sp, ios_base::openmode which) { return seekoff(off_type(sp), ios_base::beg, which); }

private:
enum { __bufSize = 4096 };
FILE* m_file;
bool m_own;
ios_base::openmode m_mode;
char_type* m_buf;

basic_filebuf(const basic_filebuf&);
basic_filebuf& operator=(const basic_filebuf&);


bool __flush()
{
if (!this->__pbeg || this->__pnext == this->__pbeg) return true;
const size_t n = static_cast<size_t>(this->__pnext - this->__pbeg);
const size_t w = fwrite(this->__pbeg, sizeof(char_type), n, m_file);
this->__pnext = this->__pbeg;
return w == n;
}

static const char* __fopen_mode(ios_base::openmode m)
{
const bool b = (m & ios_base::binary) != 0;
switch (m & ~ios_base::binary) {
case ios_base::out: case ios_base::out | ios_base::trunc: return b ? "wb" : "w";
case ios_base::out | ios_base::app: case ios_base::app: return b ? "ab" : "a";
case ios_base::in: return b ? "rb" : "r";
case ios_base::in | ios_base::out: return b ? "r+b" : "r+";
case ios_base::in | ios_base::out | ios_base::trunc: return b ? "w+b" : "w+";
case ios_base::in | ios_base::out | ios_base::app: case ios_base::in | ios_base::app: return b ? "a+b" : "a+";
default: return 0;
}
}
};

template <class charT, class traits = char_traits<charT> >
class basic_ifstream : public basic_istream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
basic_ifstream() : basic_istream<charT, traits>(&m_sb) {}
explicit basic_ifstream(const char* name, ios_base::openmode mode = ios_base::in) : basic_istream<charT, traits>(&m_sb) { open(name, mode); }
virtual ~basic_ifstream() {}
basic_filebuf<charT, traits>* rdbuf() const { return const_cast<basic_filebuf<charT, traits>*>(&m_sb); }
bool is_open() const { return m_sb.is_open(); }
void open(const char* name, ios_base::openmode mode = ios_base::in) { if (!m_sb.open(name, mode | ios_base::in)) this->setstate(ios_base::failbit); }
void close() { if (!m_sb.close()) this->setstate(ios_base::failbit); }
private:
basic_filebuf<charT, traits> m_sb;
};

template <class charT, class traits = char_traits<charT> >
class basic_ofstream : public basic_ostream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
basic_ofstream() : basic_ostream<charT, traits>(&m_sb) {}
explicit basic_ofstream(const char* name, ios_base::openmode mode = ios_base::out) : basic_ostream<charT, traits>(&m_sb) { open(name, mode); }
virtual ~basic_ofstream() {}
basic_filebuf<charT, traits>* rdbuf() const { return const_cast<basic_filebuf<charT, traits>*>(&m_sb); }
bool is_open() const { return m_sb.is_open(); }
void open(const char* name, ios_base::openmode mode = ios_base::out) { if (!m_sb.open(name, mode | ios_base::out)) this->setstate(ios_base::failbit); }
void close() { if (!m_sb.close()) this->setstate(ios_base::failbit); }
private:
basic_filebuf<charT, traits> m_sb;
};

template <class charT, class traits = char_traits<charT> >
class basic_fstream : public basic_iostream<charT, traits> {
public:
typedef charT char_type;
typedef typename traits::int_type int_type;
typedef typename traits::pos_type pos_type;
typedef typename traits::off_type off_type;
typedef traits traits_type;
basic_fstream() : basic_iostream<charT, traits>(&m_sb) {}
explicit basic_fstream(const char* name, ios_base::openmode mode = ios_base::in | ios_base::out) : basic_iostream<charT, traits>(&m_sb) { open(name, mode); }
virtual ~basic_fstream() {}
basic_filebuf<charT, traits>* rdbuf() const { return const_cast<basic_filebuf<charT, traits>*>(&m_sb); }
bool is_open() const { return m_sb.is_open(); }
void open(const char* name, ios_base::openmode mode = ios_base::in | ios_base::out) { if (!m_sb.open(name, mode)) this->setstate(ios_base::failbit); }
void close() { if (!m_sb.close()) this->setstate(ios_base::failbit); }
private:
basic_filebuf<charT, traits> m_sb;
};

typedef basic_filebuf<char, char_traits<char> > filebuf;
typedef basic_filebuf<wchar_t, char_traits<wchar_t> > wfilebuf;
typedef basic_ifstream<char, char_traits<char> > ifstream;
typedef basic_ifstream<wchar_t, char_traits<wchar_t> > wifstream;
typedef basic_ofstream<char, char_traits<char> > ofstream;
typedef basic_ofstream<wchar_t, char_traits<wchar_t> > wofstream;
typedef basic_fstream<char, char_traits<char> > fstream;
typedef basic_fstream<wchar_t, char_traits<wchar_t> > wfstream;

}
namespace cppparse {

struct Expr {
enum Kind { IntLit, FloatLit, CharLit, StringLit, BoolLit, Name, Member, Index, Call, Unary, Postfix,
Binary, Assign, Cond, Cast, SizeOf, New, Delete, This, Comma, Throw, Error };
enum SymKind { SymNone, SymLocal, SymParam, SymField, SymGlobal, SymFunction, SymMethod,
SymEnumerator, SymType, SymUnknown };

Kind kind;
std::string text;
std::vector<Expr*> kids;
int line;
bool arrow;
bool newArray;
std::string typeText;


const Type* type;
bool lvalue;
SymKind sym;
int index;
const ClassInfo* cls;
const FunctionInfo* func;
const VariableInfo* var;
bool isVirtualCall;
bool isConstant;
long cval;
double fval;

Expr();
};

struct Stmt {
enum Kind { Block, Decl, ExprStmt, If, While, DoWhile, For, Switch, Case, Default, Break, Continue,
Return, Try, Catch, Empty, Unsupported };

Kind kind;
int line;
std::vector<Stmt*> kids;
Expr* cond;
Expr* expr;
Stmt* init;
Expr* step;
std::string typeText;
std::string name;
std::vector<Expr*> args;
bool ctorStyle;
int localIndex;
std::string text;

Stmt();
};

struct AstLocal {
std::string name;
std::string typeText;
const Type* type;
int line;
bool addressTaken;
AstLocal() : type(0), line(0), addressTaken(false) {}
};

class AstArena {
public:
AstArena() {}
~AstArena();
Expr* expr(Expr::Kind k, int line);
Stmt* stmt(Stmt::Kind k, int line);
private:
AstArena(const AstArena&);
AstArena& operator=(const AstArena&);
std::vector<Expr*> m_exprs;
std::vector<Stmt*> m_stmts;
};


struct InitEntry {
std::string name;
std::vector<Expr*> args;
int line;
InitEntry() : line(0) {}
};

struct FunctionAst {
const FunctionInfo* fn;
Stmt* body;
std::vector<InitEntry> inits;
std::vector<AstLocal> locals;
std::vector<std::pair<std::string, std::string> > localTypedefs;
std::vector<std::pair<std::string, long> > localEnumerators;
std::vector<const Type*> paramTypes;
const Type* returnType;
bool parsed;
bool checked;
std::vector<std::string> errors;
FunctionAst() : fn(0), body(0), returnType(0), parsed(false), checked(false) {}
};

void dumpExpr(const Expr* e, std::ostream& os, int indent);
void dumpStmt(const Stmt* s, std::ostream& os, int indent);
void dumpFunctionAst(const FunctionAst& ast, std::ostream& os);
const char* exprKindName(Expr::Kind k);
const char* stmtKindName(Stmt::Kind k);

}
namespace std {

template <class K>
struct __self_of {
const K& operator()(const K& v) const { return v; }
};

template <class K, class C = less<K> >
class set {
public:
typedef K key_type;
typedef K value_type;
typedef size_t size_type;
typedef C key_compare;
typedef __tree<K, K, __self_of<K>, C> tree_type;
typedef typename tree_type::iterator iterator;
typedef typename tree_type::iterator const_iterator;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<iterator> const_reverse_iterator;

set() {}
set(const set& o) : m_tree(o.m_tree) {}
template <class It> set(It first, It last) { for (; first != last; ++first) m_tree.insert(*first); }
template <class It> void insert(It first, It last) { for (; first != last; ++first) m_tree.insert(*first); }
set& operator=(const set& o) { m_tree = o.m_tree; return *this; }

size_t size() const { return m_tree.size(); }
bool empty() const { return m_tree.empty(); }
void clear() { m_tree.clear(); }
iterator begin() const { return m_tree.begin(); }
iterator end() const { return m_tree.end(); }
reverse_iterator rbegin() const { return reverse_iterator(end()); }
reverse_iterator rend() const { return reverse_iterator(begin()); }
void swap(set& o) { m_tree.swap(o.m_tree); }

iterator find(const K& k) const { return m_tree.find(k); }
size_t count(const K& k) const { return m_tree.count(k); }
iterator lower_bound(const K& k) const { return m_tree.lower_bound(k); }
iterator upper_bound(const K& k) const { return m_tree.upper_bound(k); }

pair<iterator, bool> insert(const K& v) { return m_tree.insert(v); }
iterator insert(iterator, const K& v) { return m_tree.insert(v).first; }

void erase(iterator at) { m_tree.erase(at); }
size_t erase(const K& k) { return m_tree.erase(k); }
void erase(iterator first, iterator last) { m_tree.erase(first, last); }

private:
tree_type m_tree;
};

template <class K, class C>
void swap(set<K, C>& a, set<K, C>& b) { a.swap(b); }

template <class K, class C = less<K> >
class multiset {
public:
typedef K key_type;
typedef K value_type;
typedef size_t size_type;
typedef C key_compare;
typedef __tree<K, K, __self_of<K>, C> tree_type;
typedef typename tree_type::iterator iterator;
typedef typename tree_type::iterator const_iterator;
typedef std::reverse_iterator<iterator> reverse_iterator;
typedef std::reverse_iterator<iterator> const_reverse_iterator;

multiset() {}
multiset(const multiset& o) : m_tree(o.m_tree) {}
template <class It> multiset(It first, It last) { for (; first != last; ++first) m_tree.insertEqual(*first); }
multiset& operator=(const multiset& o) { m_tree = o.m_tree; return *this; }

size_t size() const { return m_tree.size(); }
bool empty() const { return m_tree.empty(); }
void clear() { m_tree.clear(); }
iterator begin() const { return m_tree.begin(); }
iterator end() const { return m_tree.end(); }
reverse_iterator rbegin() const { return reverse_iterator(end()); }
reverse_iterator rend() const { return reverse_iterator(begin()); }
void swap(multiset& o) { m_tree.swap(o.m_tree); }

iterator find(const K& k) const { return m_tree.find(k); }
size_t count(const K& k) const { return m_tree.countEqual(k); }
iterator lower_bound(const K& k) const { return m_tree.lower_bound(k); }
iterator upper_bound(const K& k) const { return m_tree.upper_bound(k); }
pair<iterator, iterator> equal_range(const K& k) const { return pair<iterator, iterator>(lower_bound(k), upper_bound(k)); }

iterator insert(const K& v) { return m_tree.insertEqual(v); }
iterator insert(iterator, const K& v) { return m_tree.insertEqual(v); }
template <class It> void insert(It first, It last) { for (; first != last; ++first) m_tree.insertEqual(*first); }
void erase(iterator at) { m_tree.erase(at); }
size_t erase(const K& k) { return m_tree.eraseEqual(k); }
void erase(iterator first, iterator last) { m_tree.erase(first, last); }

private:
tree_type m_tree;
};

template <class K, class C>
void swap(multiset<K, C>& a, multiset<K, C>& b) { a.swap(b); }

}
namespace cppparse {


struct IrOperand {
enum Kind { None, Temp, Imm, FImm, Local, Global, Block, Str };
Kind kind;
int id;
long ival;
double fval;
std::string name;
const Type* type;

IrOperand() : kind(None), id(-1), ival(0), fval(0), type(0) {}
static IrOperand temp(int id, const Type* t) { IrOperand o; o.kind = Temp; o.id = id; o.type = t; return o; }
static IrOperand imm(long v, const Type* t) { IrOperand o; o.kind = Imm; o.ival = v; o.type = t; return o; }
static IrOperand fimm(double v, const Type* t) { IrOperand o; o.kind = FImm; o.fval = v; o.type = t; return o; }
static IrOperand local(int idx, const Type* t) { IrOperand o; o.kind = Local; o.id = idx; o.type = t; return o; }
static IrOperand global(const std::string& n, const Type* t) { IrOperand o; o.kind = Global; o.name = n; o.type = t; return o; }
static IrOperand block(int id) { IrOperand o; o.kind = Block; o.id = id; return o; }
static IrOperand str(const std::string& s, const Type* t) { IrOperand o; o.kind = Str; o.name = s; o.type = t; return o; }
bool isConst() const { return kind == Imm || kind == FImm; }
std::string str() const;
};

struct IrInst {
enum Op { Const, FConst, StrConst, Copy, LoadLocal, StoreLocal, AddrLocal, LoadGlobal, StoreGlobal, AddrGlobal,
LoadMem, StoreMem, AddrField, AddrIndex, Bin, Un, Cmp, Conv, Call, VCall, Br, CondBr, Ret, Throw,
TryBegin, TryEnd, CatchParam, CatchEnd, Unreachable, Nop, Phi, AddrTls, Intrinsic };
Op op;
std::string sub;
int dst;
const Type* type;
std::vector<IrOperand> args;
int line;
long extra;
bool nothrow;
bool ownMember;

bool isVolatile;
bool variadic;

int scope;




IrInst() : op(Nop), dst(-1), type(0), line(0), extra(0), nothrow(false), ownMember(false), isVolatile(false), variadic(false), scope(0) {}
bool pure() const;
bool readsMemory() const;
bool mayTrap() const;
bool isTerminator() const { return op == Br || op == CondBr || op == Ret || op == Throw || op == Unreachable; }
bool mayThrow() const { return op == Throw || op == VCall || (op == Call && !nothrow); }
std::string str() const;
};

struct IrBlock {
int id;
std::string label;
std::vector<IrInst> insts;
std::vector<int> succs;
std::vector<int> preds;
IrBlock() : id(0) {}
};

struct IrLocal {
std::string name;
const Type* type;
int size;
int align;
bool addressTaken;
bool isParam;
bool isThis;
bool nonNull;

int pointee;

bool ehFlag;

bool source;
std::string debugName;
int debugType;
int debugParam;
int block;
bool byAddress;

bool staleStores;
bool promoted;
IrLocal() : type(0), size(8), align(8), addressTaken(false), isParam(false), isThis(false), nonNull(false), pointee(0), ehFlag(false),
source(false), debugType(0), debugParam(-1), block(0), byAddress(false), staleStores(false), promoted(false) {}
};







struct IrDebugTemp {
int temp;
bool exact;
IrDebugTemp() : temp(-1), exact(false) {}
};



struct IrDebugAlias {
std::string name;
int type;
int block;
int local;
IrDebugAlias() : type(0), block(0), local(-1) {}
};


struct IrDebugStatic {
std::string name;
std::string global;
int type;
int block;
IrDebugStatic() : type(0), block(0) {}
};

struct IrFunction {
std::string name;
const FunctionInfo* fn;
std::vector<IrBlock> blocks;
std::vector<IrLocal> locals;
int nextTemp;
const Type* retType;
int paramCount;
bool hasThis;
bool hasTry;
bool punsFloat;
bool linkOnce;
bool internal;
bool replaceable;

bool variadic;
std::vector<std::string> notes;
std::map<int, const Type*> tempTypes;
std::string sourceFile;
int sourceLine;
std::string debugName;


int debugType;
std::vector<IrDebugStatic> debugStatics;
std::vector<int> debugBlocks;

bool debugInline;
bool debugOptimized;
std::map<int, IrDebugTemp> debugTemps;




std::vector<IrDebugAlias> debugAliases;
bool keepsFrame;


IrFunction() : fn(0), nextTemp(1), retType(0), paramCount(0), hasThis(false), hasTry(false), punsFloat(false), linkOnce(false), internal(false), replaceable(false), variadic(false), sourceLine(0), debugType(0), debugInline(false), debugOptimized(false), keepsFrame(false) {}
int newTemp(const Type* t) { tempTypes[nextTemp] = t; return nextTemp++; }
int newBlock(const std::string& label);




void removeStore(IrInst& in);
void computeCfg();



void computeLiveness(std::vector<std::set<int> >& liveIn, std::vector<std::set<int> >& liveOut,
const std::vector<std::vector<int> >* extraSuccs = 0) const;
int instCount() const;
const Type* typeOf(int temp) const;
};

std::string printIr(const IrFunction& f);

}
namespace cppparse {

struct LoopInfo {
int header;
int latch;
std::vector<int> blocks;
int preheader;
LoopInfo() : header(-1), latch(-1), preheader(-1) {}
};

class Optimizer {
public:
Optimizer(int level, const std::map<std::string, IrFunction*>& functions);

void run(IrFunction& f, std::vector<std::string>& log, std::string* ssaForm = 0);





void runLocal(IrFunction& f, std::vector<std::string>& log);
void runInterprocedural(IrFunction& f, std::vector<std::string>& log);
void runSsa(IrFunction& f, std::vector<std::string>& log, std::string* ssaForm);


static void dominators(const IrFunction& f, std::vector<int>& idom);
static void naturalLoops(const IrFunction& f, std::vector<LoopInfo>& loops);
static bool dominates(const std::vector<int>& idom, int a, int b);





static int removeDeadRegions(IrFunction& f);

private:
int constantFold(IrFunction& f);
int copyPropagation(IrFunction& f);
int algebraic(IrFunction& f);
int localCse(IrFunction& f);
int deadCode(IrFunction& f);
int deadStores(IrFunction& f);
int simplifyCfg(IrFunction& f);
int licm(IrFunction& f);
int inlineCalls(IrFunction& f, int maxInsts, int maxInstsInLoop);
int unrollLoops(IrFunction& f, int maxTrip, int maxBody);
int level1(IrFunction& f, std::vector<std::string>& log);

int m_level;
const std::map<std::string, IrFunction*>& m_functions;
int m_inlined;
};

}
typedef long long int64;
typedef unsigned long long uint64;

const uint64 uint64Max = ~static_cast<uint64>(0);
const int64 int64Max = static_cast<int64>(uint64Max >> 1);
const int64 int64Min = -int64Max - 1;
namespace cppparse {


std::string trim(const std::string& s);
std::string toLower(const std::string& s);
bool startsWith(const std::string& s, const std::string& prefix);
bool endsWith(const std::string& s, const std::string& suffix);
bool iequals(const std::string& a, const std::string& b);
void split(const std::string& s, char sep, std::vector<std::string>& out, bool keepEmpty = false);
std::string intToString(int v);
std::string int64ToString(int64 v);
std::string replaceAll(const std::string& s, const std::string& from, const std::string& to);
std::string padRight(const std::string& s, size_t width);
bool contains(const std::vector<std::string>& v, const std::string& s);
void addUnique(std::vector<std::string>& v, const std::string& s);
void addUniqueInt(std::vector<int>& v, int x);
std::string stripTemplateArgs(const std::string& s);
bool isMacroLike(const std::string& word);

enum LibraryOrigin {
OriginUnknown, OriginC90Function, OriginC90Macro, OriginC99Function, OriginCpp98, OriginCppLater,
OriginPosix, OriginMsvcCrt, OriginWin32Function, OriginWin32Macro
};
LibraryOrigin libraryNameOrigin(const std::string& name);
const char* libraryOriginText(LibraryOrigin origin);
bool isStandardLibraryName(const std::string& name);
bool isKnownLibraryName(const std::string& name);
bool isDoubleMathFunction(const std::string& name);
std::string lastComponent(const std::string& qualified);
std::string xmlEscape(const std::string& s);
std::string xmlDecode(const std::string& s);


std::string normalizeSlashes(const std::string& p);
std::string dirName(const std::string& p);
std::string baseName(const std::string& p);
std::string extension(const std::string& p);
bool isAbsolutePath(const std::string& p);
std::string normalizePath(const std::string& p);
std::string joinPath(const std::string& dir, const std::string& rel);
std::string currentDirectory();
std::string absolutePath(const std::string& p);
std::string relativeTo(const std::string& base, const std::string& path);
bool samePath(const std::string& a, const std::string& b);
bool isHeaderExtension(const std::string& ext);
bool isSourceExtension(const std::string& ext);


bool fileExists(const std::string& p);
bool isDirectory(const std::string& p);


int expandWildcards(const std::string& pattern, std::vector<std::string>& out);


bool readResponseFile(const std::string& path, std::vector<std::string>& args);





void findSourceFiles(const std::string& dir, std::vector<std::string>& headers, std::vector<std::string>& sources,
std::vector<std::string>& dirsWithHeaders, int depth = 0,
const std::vector<std::string>* excluded = 0, std::vector<std::string>* skipped = 0);

bool readFile(const std::string& p, std::string& out);

bool readFileBytes(const std::string& p, std::string& out);
void dropByteOrderMark(std::string& text);


std::string debugPath(const std::string& p);
bool writeFile(const std::string& p, const std::string& content);

}
namespace cppparse {

struct SsaStats {
int promotedLocals;
int phisInserted;
int phisRemoved;
int copiesInserted;
int edgesSplit;
SsaStats() : promotedLocals(0), phisInserted(0), phisRemoved(0), copiesInserted(0), edgesSplit(0) {}
};

void toSsa(IrFunction& f, SsaStats& stats);
int simplifyPhis(IrFunction& f);
int gvn(IrFunction& f);
void fromSsa(IrFunction& f, SsaStats& stats);
bool isSsa(const IrFunction& f);
bool promotableLocal(const IrFunction& f, int local);

std::string operandKey(const IrOperand& o);

}
namespace cppparse {

namespace {

struct Def { int block; int index; Def() : block(-1), index(-1) {} };

void collectDefs(const IrFunction& f, std::map<int, Def>& defs)
{
defs.clear();
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i)
if (f.blocks[b].insts[i].dst >= 0) { Def d; d.block = static_cast<int>(b); d.index = static_cast<int>(i); defs[f.blocks[b].insts[i].dst] = d; }
}

void countDefs(const IrFunction& f, std::map<int, int>& defs)
{
defs.clear();
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i)
if (f.blocks[b].insts[i].dst >= 0) defs[f.blocks[b].insts[i].dst]++;
}

void countUses(const IrFunction& f, std::map<int, int>& uses)
{
uses.clear();
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i)
for (size_t a = 0; a < f.blocks[b].insts[i].args.size(); ++a)
if (f.blocks[b].insts[i].args[a].kind == IrOperand::Temp) uses[f.blocks[b].insts[i].args[a].id]++;
}




int eraseBlocks(IrFunction& f, const std::vector<bool>& keep)
{
std::vector<int> remap(f.blocks.size(), -1);
std::vector<IrBlock> kept;
int removed = 0;
for (size_t b = 0; b < f.blocks.size(); ++b) {
if (!keep[b]) { ++removed; continue; }
remap[b] = static_cast<int>(kept.size());
kept.push_back(f.blocks[b]);
}
if (removed == 0) return 0;
for (size_t b = 0; b < kept.size(); ++b) {
kept[b].id = static_cast<int>(b);
for (size_t i = 0; i < kept[b].insts.size(); ++i) {
IrInst& phi = kept[b].insts[i];
if (phi.op != IrInst::Phi) continue;
std::vector<IrOperand> live;
for (size_t x = 0; x + 1 < phi.args.size(); x += 2) {
const int old = phi.args[x + 1].kind == IrOperand::Block ? phi.args[x + 1].id : -1;
if (old >= 0 && static_cast<size_t>(old) < remap.size() && remap[static_cast<size_t>(old)] < 0) continue;
live.push_back(phi.args[x]); live.push_back(phi.args[x + 1]);
}
phi.args.swap(live);
}
for (size_t i = 0; i < kept[b].insts.size(); ++i)
for (size_t x = 0; x < kept[b].insts[i].args.size(); ++x)
if (kept[b].insts[i].args[x].kind == IrOperand::Block) {
int old = kept[b].insts[i].args[x].id;
kept[b].insts[i].args[x].id = (old >= 0 && static_cast<size_t>(old) < remap.size() && remap[static_cast<size_t>(old)] >= 0) ? remap[static_cast<size_t>(old)] : 0;
}
}
f.blocks.swap(kept);
return removed;
}

bool isPow2(long v) { return v > 0 && (v & (v - 1)) == 0; }




int64 cvtt64(double x) { return x >= -9223372036854775808.0 && x < 9223372036854775808.0 ? static_cast<int64>(x) : int64Min; }
int64 cvtt32(double x) { return x > -2147483649.0 && x < 2147483648.0 ? static_cast<int64>(x) : (-2147483647 - 1); }
int64 floatToInt(double x, int size, bool isUnsigned)
{
if (size == 8 && isUnsigned) {
if (!(x >= 9223372036854775808.0)) return cvtt64(x);
const double y = x - 9223372036854775808.0;
return y >= 9223372036854775808.0 ? cvtt64(y) : static_cast<int64>(static_cast<uint64>(cvtt64(y)) + (static_cast<uint64>(1) << 63));
}
if (size == 8) return cvtt64(x);
if (size == 4 && isUnsigned) return static_cast<int64>(static_cast<uint64>(cvtt64(x)) & 0xFFFFFFFFu);
const int64 v = cvtt32(x);
if (size == 2) return isUnsigned ? (v & 0xFFFF) : static_cast<short>(v & 0xFFFF);
if (size == 1) return isUnsigned ? (v & 0xFF) : static_cast<signed char>(v & 0xFF);
return v;
}
int log2of(long v) { int n = 0; while (v > 1) { v >>= 1; ++n; } return n; }

std::string instKey(const IrInst& in)
{

bool addr = in.op == IrInst::AddrField || in.op == IrInst::AddrIndex || in.op == IrInst::AddrLocal || in.op == IrInst::AddrGlobal || in.op == IrInst::AddrTls;
std::string k = intToString(static_cast<int>(in.op)) + "|" + in.sub + "|" + intToString(static_cast<int>(in.extra)) + "|" + (in.type && !addr ? in.type->str() : "") + "|";
for (size_t a = 0; a < in.args.size(); ++a) k += operandKey(in.args[a]) + ",";
return k;
}

long foldInt(const std::string& sub, long x, long y, bool& ok)
{
ok = true;
if (sub == "add") return x + y;
if (sub == "sub") return x - y;
if (sub == "mul") return x * y;

const unsigned long ux = static_cast<unsigned long>(x), uy = static_cast<unsigned long>(y);
if (sub == "sdiv" || sub == "srem") { if (y == 0 || (y == -1 && x < -2147483647)) { ok = false; return 0; } return sub == "sdiv" ? x / y : x % y; }
if (sub == "udiv" || sub == "urem") { if (y == 0 || x < 0 || y < 0) { ok = false; return 0; } return static_cast<long>(sub == "udiv" ? ux / uy : ux % uy); }
if (sub == "shl") return (y >= 0 && y < 32) ? static_cast<long>(ux << y) : 0;
if (sub == "ashr") return (y >= 0 && y < 32) ? (x >> y) : 0;
if (sub == "lshr") { if (x < 0) { ok = false; return 0; } return (y >= 0 && y < 32) ? static_cast<long>(ux >> y) : 0; }
if (sub == "and") return x & y;
if (sub == "or") return x | y;
if (sub == "xor") return x ^ y;
if (sub == "eq") return x == y;
if (sub == "ne") return x != y;
if (sub == "slt") return x < y;
if (sub == "sle") return x <= y;
if (sub == "sgt") return x > y;
if (sub == "sge") return x >= y;
if (sub == "ult") return ux < uy;
if (sub == "ule") return ux <= uy;
if (sub == "ugt") return ux > uy;
if (sub == "uge") return ux >= uy;
ok = false;
return 0;
}



bool foldWideInt(const std::string& sub, long a, long b, long& out)
{
const int64 x = a, y = b;
const uint64 ux = static_cast<uint64>(x), uy = static_cast<uint64>(y);
uint64 r;
if (sub == "add") r = ux + uy;
else if (sub == "sub") r = ux - uy;
else if (sub == "mul") r = ux * uy;
else if (sub == "sdiv" || sub == "srem") { if (y == 0 || y == -1) return false; r = static_cast<uint64>(sub == "sdiv" ? x / y : x % y); }
else if (sub == "udiv" || sub == "urem") { if (y == 0) return false; r = sub == "udiv" ? ux / uy : ux % uy; }
else if (sub == "shl" || sub == "ashr" || sub == "lshr") {
if (y < 0 || y > 63) return false;
r = sub == "shl" ? ux << y : sub == "lshr" ? ux >> y : static_cast<uint64>(x >> y);
}
else if (sub == "and") r = ux & uy;
else if (sub == "or") r = ux | uy;
else if (sub == "xor") r = ux ^ uy;
else return false;
const int64 s = static_cast<int64>(r);
if (static_cast<int64>(static_cast<long>(s)) != s) return false;
out = static_cast<long>(s);
return true;
}

bool isWideInt(const Type* t)
{
return t && t->kind != Type::Double && t->builtinSize() == 8;
}


bool signBit(double d)
{
unsigned char bytes[sizeof(double)];
std::memcpy(bytes, &d, sizeof(double));
return (bytes[sizeof(double) - 1] & 0x80) != 0;
}

double foldFloat(const std::string& sub, double x, double y, bool& ok, bool& isCmp, long& cmp)
{
ok = true; isCmp = false; cmp = 0;
if (sub == "fadd") return x + y;
if (sub == "fsub") return x - y;
if (sub == "fmul") return x * y;
if (sub == "fdiv") { if (y == 0.0) { ok = false; return 0; } return x / y; }
isCmp = true;
if (sub == "feq") cmp = x == y; else if (sub == "fne") cmp = x != y; else if (sub == "flt") cmp = x < y;
else if (sub == "fle") cmp = x <= y; else if (sub == "fgt") cmp = x > y; else if (sub == "fge") cmp = x >= y;
else ok = false;
return 0;
}




void renameDebugTemp(IrFunction& f, int from, const IrOperand& to)
{
for (std::map<int, IrDebugTemp>::iterator d = f.debugTemps.begin(); d != f.debugTemps.end();) {
if (d->second.temp != from) { ++d; continue; }
if (to.kind != IrOperand::Temp) { f.debugTemps.erase(d++); continue; }
d->second.temp = to.id;
d->second.exact = false;
++d;
}
}



bool onCycle(const std::vector<std::vector<int> >& succ, int b)
{
std::vector<bool> seen(succ.size(), false);
std::vector<int> work(succ[static_cast<size_t>(b)]);
while (!work.empty()) {
const int x = work.back(); work.pop_back();
if (x == b) return true;
if (x < 0 || static_cast<size_t>(x) >= seen.size() || seen[static_cast<size_t>(x)]) continue;
seen[static_cast<size_t>(x)] = true;
work.insert(work.end(), succ[static_cast<size_t>(x)].begin(), succ[static_cast<size_t>(x)].end());
}
return false;
}





void verifyDebugTemps(IrFunction& f)
{
if (f.debugTemps.empty()) return;
std::map<int, int> count, block;
std::vector<std::vector<int> > succ(f.blocks.size());
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.dst >= 0) { ++count[in.dst]; block[in.dst] = static_cast<int>(b); }
if (in.op != IrInst::Br && in.op != IrInst::CondBr && in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a) if (in.args[a].kind == IrOperand::Block) succ[b].push_back(in.args[a].id);
}



std::vector<int> handlers;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a) if (in.args[a].kind == IrOperand::Block) handlers.push_back(in.args[a].id);
}
if (!handlers.empty()) for (size_t b = 0; b < succ.size(); ++b) succ[b].insert(succ[b].end(), handlers.begin(), handlers.end());
for (std::map<int, IrDebugTemp>::iterator d = f.debugTemps.begin(); d != f.debugTemps.end();) {
const std::map<int, int>::const_iterator c = count.find(d->second.temp);
const bool keep = c != count.end() && c->second == 1 && (d->second.exact || !onCycle(succ, block[d->second.temp]));
if (keep) ++d; else f.debugTemps.erase(d++);
}
}

void replaceTempUses(IrFunction& f, int from, const IrOperand& to)
{
if (!f.debugTemps.empty()) renameDebugTemp(f, from, to);
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i)
for (size_t a = 0; a < f.blocks[b].insts[i].args.size(); ++a) {
IrOperand& o = f.blocks[b].insts[i].args[a];
if (o.kind == IrOperand::Temp && o.id == from) { const Type* t = o.type; o = to; if (!o.type) o.type = t; }
}
}

}

Optimizer::Optimizer(int level, const std::map<std::string, IrFunction*>& functions)
: m_level(level), m_functions(functions), m_inlined(0)
{
}



void Optimizer::dominators(const IrFunction& f, std::vector<int>& idom)
{
size_t n = f.blocks.size();
idom.assign(n, -1);
if (n == 0) return;

std::vector<int> order;
std::vector<bool> seen(n, false);
std::vector<std::pair<int, size_t> > stack;
stack.push_back(std::make_pair(0, static_cast<size_t>(0)));
seen[0] = true;
while (!stack.empty()) {
int b = stack.back().first;
size_t& i = stack.back().second;
const std::vector<int>& succs = f.blocks[static_cast<size_t>(b)].succs;
if (i < succs.size()) {
int s = succs[i++];
if (s >= 0 && static_cast<size_t>(s) < n && !seen[static_cast<size_t>(s)]) { seen[static_cast<size_t>(s)] = true; stack.push_back(std::make_pair(s, static_cast<size_t>(0))); }
} else { order.push_back(b); stack.pop_back(); }
}
std::reverse(order.begin(), order.end());
std::vector<int> rpoIndex(n, -1);
for (size_t i = 0; i < order.size(); ++i) rpoIndex[static_cast<size_t>(order[i])] = static_cast<int>(i);
idom[0] = 0;
bool changed = true;
while (changed) {
changed = false;
for (size_t k = 1; k < order.size(); ++k) {
int b = order[k];
const std::vector<int>& preds = f.blocks[static_cast<size_t>(b)].preds;
int newIdom = -1;
for (size_t p = 0; p < preds.size(); ++p) {
int pr = preds[p];
if (idom[static_cast<size_t>(pr)] < 0) continue;
if (newIdom < 0) { newIdom = pr; continue; }
int a = pr, c = newIdom;
while (a != c) {
while (rpoIndex[static_cast<size_t>(a)] > rpoIndex[static_cast<size_t>(c)]) a = idom[static_cast<size_t>(a)];
while (rpoIndex[static_cast<size_t>(c)] > rpoIndex[static_cast<size_t>(a)]) c = idom[static_cast<size_t>(c)];
}
newIdom = a;
}
if (newIdom >= 0 && idom[static_cast<size_t>(b)] != newIdom) { idom[static_cast<size_t>(b)] = newIdom; changed = true; }
}
}
}

bool Optimizer::dominates(const std::vector<int>& idom, int a, int b)
{
if (a == b) return true;
int x = b;
for (int guard = 0; guard < 100000 && x >= 0; ++guard) {
if (x == a) return true;
if (x == 0) return false;
int next = idom[static_cast<size_t>(x)];
if (next == x) return false;
x = next;
}
return false;
}

void Optimizer::naturalLoops(const IrFunction& f, std::vector<LoopInfo>& loops)
{
loops.clear();
std::vector<int> idom;
dominators(f, idom);
for (size_t b = 0; b < f.blocks.size(); ++b) {
if (idom[b] < 0) continue;
for (size_t s = 0; s < f.blocks[b].succs.size(); ++s) {
int h = f.blocks[b].succs[s];
if (!dominates(idom, h, static_cast<int>(b))) continue;
LoopInfo L;
L.header = h;
L.latch = static_cast<int>(b);
std::set<int> body;
body.insert(h);
std::vector<int> work;
if (static_cast<int>(b) != h) { body.insert(static_cast<int>(b)); work.push_back(static_cast<int>(b)); }
while (!work.empty()) {
int x = work.back(); work.pop_back();
const std::vector<int>& preds = f.blocks[static_cast<size_t>(x)].preds;
for (size_t p = 0; p < preds.size(); ++p) if (body.insert(preds[p]).second) work.push_back(preds[p]);
}
for (std::set<int>::iterator it = body.begin(); it != body.end(); ++it) L.blocks.push_back(*it);

bool merged = false;
for (size_t k = 0; k < loops.size(); ++k)
if (loops[k].header == h) {
for (size_t x = 0; x < L.blocks.size(); ++x) addUniqueInt(loops[k].blocks, L.blocks[x]);
merged = true;
break;
}
if (!merged) loops.push_back(L);
}
}
}



int Optimizer::constantFold(IrFunction& f)
{
int changes = 0;
std::map<int, Def> defs;
collectDefs(f, defs);
std::map<int, int> defCount;
countDefs(f, defCount);

for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
for (size_t a = 0; a < in.args.size(); ++a) {
IrOperand& o = in.args[a];
if (o.kind != IrOperand::Temp) continue;
if (defCount[o.id] != 1) continue;
std::map<int, Def>::iterator d = defs.find(o.id);
if (d == defs.end()) continue;
const IrInst& di = f.blocks[static_cast<size_t>(d->second.block)].insts[static_cast<size_t>(d->second.index)];
if (di.op == IrInst::Const && di.args.size() == 1) { const Type* t = o.type; o = di.args[0]; o.type = t ? t : di.type; ++changes; }
else if (di.op == IrInst::FConst && di.args.size() == 1) { const Type* t = o.type; o = di.args[0]; o.type = t ? t : di.type; ++changes; }
}
}

for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if ((in.op == IrInst::Bin || in.op == IrInst::Cmp) && in.args.size() == 2 && in.args[0].isConst() && in.args[1].isConst()) {
bool fl = in.args[0].kind == IrOperand::FImm || in.args[1].kind == IrOperand::FImm || in.sub[0] == 'f';
if (fl) {
double x = in.args[0].kind == IrOperand::FImm ? in.args[0].fval : static_cast<double>(in.args[0].ival);
double y = in.args[1].kind == IrOperand::FImm ? in.args[1].fval : static_cast<double>(in.args[1].ival);

if (in.args[0].type && in.args[0].type->kind == Type::Float) x = static_cast<double>(static_cast<float>(x));
if (in.args[1].type && in.args[1].type->kind == Type::Float) y = static_cast<double>(static_cast<float>(y));
bool ok, isCmp; long c;
double r = foldFloat(in.sub, x, y, ok, isCmp, c);
if (!ok) continue;
if (!isCmp && in.type && in.type->kind == Type::Float) r = static_cast<double>(static_cast<float>(r));
IrInst n; n.dst = in.dst; n.line = in.line; n.scope = in.scope; n.type = in.type;
if (isCmp) { n.op = IrInst::Const; n.args.push_back(IrOperand::imm(c, in.type)); }
else { n.op = IrInst::FConst; n.args.push_back(IrOperand::fimm(r, in.type)); }
in = n; ++changes;
} else {
bool ok;
long r = 0;
if (in.op == IrInst::Bin && isWideInt(in.type)) ok = foldWideInt(in.sub, in.args[0].ival, in.args[1].ival, r);
else r = foldInt(in.sub, in.args[0].ival, in.args[1].ival, ok);
if (!ok) continue;
IrInst n; n.op = IrInst::Const; n.dst = in.dst; n.line = in.line; n.scope = in.scope; n.type = in.type;
n.args.push_back(IrOperand::imm(r, in.type));
in = n; ++changes;
}
} else if (in.op == IrInst::Un && in.args.size() == 1 && in.args[0].isConst()) {
IrInst n; n.dst = in.dst; n.line = in.line; n.scope = in.scope; n.type = in.type;
if (in.sub == "neg" && in.args[0].kind == IrOperand::Imm) {
if (in.args[0].ival == -2147483647L - 1 && isWideInt(in.type)) continue;
n.op = IrInst::Const; n.args.push_back(IrOperand::imm(static_cast<long>(0UL - static_cast<unsigned long>(in.args[0].ival)), in.type));
}
else if (in.sub == "fneg" && in.args[0].kind == IrOperand::FImm) { n.op = IrInst::FConst; n.args.push_back(IrOperand::fimm(-in.args[0].fval, in.type)); }
else if (in.sub == "not" && in.args[0].kind == IrOperand::Imm) { n.op = IrInst::Const; n.args.push_back(IrOperand::imm(~in.args[0].ival, in.type)); }
else continue;
in = n; ++changes;
} else if (in.op == IrInst::Conv && in.args.size() == 1 && in.args[0].isConst() && in.type) {
IrInst n; n.dst = in.dst; n.line = in.line; n.scope = in.scope; n.type = in.type;
const IrOperand& o = in.args[0];
if (in.type->isFloating()) {
double d = o.kind == IrOperand::FImm ? o.fval : static_cast<double>(o.ival);

if (o.kind == IrOperand::FImm && o.type && o.type->kind == Type::Float) d = static_cast<double>(static_cast<float>(d));

if (o.kind == IrOperand::Imm && in.sub == "uitofp" && o.type && o.type->builtinSize() == 4) d = static_cast<double>(static_cast<unsigned long>(o.ival));
else if (o.kind == IrOperand::Imm && in.sub == "uitofp" && o.ival < 0) continue;
if (in.type->kind == Type::Float) d = static_cast<double>(static_cast<float>(d));
n.op = IrInst::FConst; n.args.push_back(IrOperand::fimm(d, in.type));
}
else if (in.type->isIntegral() || in.type->isPointer()) {
long v = o.ival;
if (o.kind == IrOperand::FImm) {


const int size = in.type->builtinSize();
const int64 r = floatToInt(o.fval, size, in.type->isUnsigned);
if (size == 8 && (r < -2147483647 - 1 || r > 2147483647)) continue;
v = static_cast<long>(static_cast<int>(static_cast<unsigned int>(static_cast<uint64>(r) & 0xFFFFFFFFu)));
}

if (in.sub == "zext" && v < 0 && in.type->builtinSize() > 4) continue;
if (in.sub == "trunc") { int bits = in.type->builtinSize() * 8; if (bits < 32) v = in.type->isUnsigned ? (v & ((1L << bits) - 1)) : ((v << (32 - bits)) >> (32 - bits)); }
if (in.type->kind == Type::Bool) v = v != 0;
n.op = IrInst::Const; n.args.push_back(IrOperand::imm(v, in.type));
} else continue;
in = n; ++changes;
} else if (in.op == IrInst::Copy && in.args.size() == 1 && in.args[0].isConst()) {
in.op = in.args[0].kind == IrOperand::FImm ? IrInst::FConst : IrInst::Const;
++changes;
} else if (in.op == IrInst::CondBr && in.args.size() == 3 && in.args[0].isConst()) {
bool taken = in.args[0].kind == IrOperand::FImm ? in.args[0].fval != 0.0 : in.args[0].ival != 0;
IrOperand target = taken ? in.args[1] : in.args[2];
in.op = IrInst::Br; in.args.clear(); in.args.push_back(target);
++changes;
}
}
return changes;
}

namespace {



bool sameRepresentation(const Type* a, const Type* b)
{
if (a == b) return true;
if (!a || !b || a->isFloating() != b->isFloating()) return false;
const int n = a->builtinSize();
if (n == 0 || n != b->builtinSize()) return false;
return n >= 4 || (a->isUnsigned || a->kind == Type::Bool) == (b->isUnsigned || b->kind == Type::Bool);
}



bool disjoint(long x, const Type* a, long y, const Type* b)
{
const int n = a ? a->builtinSize() : 0, m = b ? b->builtinSize() : 0;
return n > 0 && m > 0 && (x + n <= y || y + m <= x);
}

}

int Optimizer::copyPropagation(IrFunction& f)
{
int changes = 0;
std::map<int, int> defCount;
countDefs(f, defCount);

for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if (in.op == IrInst::Copy && in.args.size() == 1 && in.args[0].kind == IrOperand::Temp && in.dst >= 0 &&
defCount[in.dst] == 1 && defCount[in.args[0].id] == 1) {
replaceTempUses(f, in.dst, in.args[0]);
in.op = IrInst::Nop; in.dst = -1; in.args.clear();
++changes;
}
}



for (size_t b = 0; b < f.blocks.size(); ++b) {
std::map<int, IrOperand> known;
std::vector<IrInst>& insts = f.blocks[b].insts;
for (size_t i = 0; i < insts.size(); ++i) {
IrInst& in = insts[i];
if (in.op == IrInst::AddrLocal && in.args.size() == 1) { known.erase(in.args[0].id); continue; }
if (in.op == IrInst::StoreLocal && in.args.size() == 2 && in.args[0].kind == IrOperand::Local) {
int local = in.args[0].id;
if (f.locals[static_cast<size_t>(local)].addressTaken) { known.erase(local); continue; }
if ((in.args[1].kind == IrOperand::Temp && defCount[in.args[1].id] == 1) || in.args[1].isConst()) known[local] = in.args[1]; else known.erase(local);
continue;
}
if (in.op == IrInst::LoadLocal && in.args.size() == 1 && in.args[0].kind == IrOperand::Local) {
int local = in.args[0].id;
if (f.locals[static_cast<size_t>(local)].addressTaken) continue;
std::map<int, IrOperand>::iterator k = known.find(local);
if (k != known.end() && !(k->second.kind == IrOperand::Temp && k->second.id == in.dst)) {
const Type* t = in.type;
if (k->second.kind == IrOperand::Temp) {
replaceTempUses(f, in.dst, IrOperand::temp(k->second.id, t));
in.op = IrInst::Nop; in.dst = -1; in.args.clear();
} else {

in.op = k->second.kind == IrOperand::FImm ? IrInst::FConst : IrInst::Const;
in.args.clear();
in.args.push_back(k->second);
in.args[0].type = t;
}
++changes;
} else if (in.dst >= 0) known[local] = IrOperand::temp(in.dst, in.type);
continue;
}
if (in.op == IrInst::Call || in.op == IrInst::VCall || in.op == IrInst::StoreMem || in.op == IrInst::CatchParam) {

continue;
}
}
}



std::map<int, Def> defs;
collectDefs(f, defs);
for (size_t b = 0; b < f.blocks.size(); ++b) {
std::map<int, IrOperand> mem;
std::map<int, const Type*> memType;
std::vector<IrInst>& insts = f.blocks[b].insts;
for (size_t i = 0; i < insts.size(); ++i) {
IrInst& in = insts[i];
if (in.op == IrInst::StoreMem && in.args.size() == 2 && in.args[0].kind == IrOperand::Temp) {
int addr = in.args[0].id;
std::map<int, Def>::iterator da = defs.find(addr);
const IrInst* ad = da == defs.end() ? 0 : &f.blocks[static_cast<size_t>(da->second.block)].insts[static_cast<size_t>(da->second.index)];
for (std::map<int, IrOperand>::iterator m = mem.begin(); m != mem.end();) {
bool keep = false;
if (m->first == addr) keep = true;
else {
std::map<int, Def>::iterator db = defs.find(m->first);
const IrInst* bd = db == defs.end() ? 0 : &f.blocks[static_cast<size_t>(db->second.block)].insts[static_cast<size_t>(db->second.index)];
if (ad && bd && ad->op == IrInst::AddrField && bd->op == IrInst::AddrField && ad->args.size() == 1 && bd->args.size() == 1 &&
ad->args[0].kind == IrOperand::Temp && bd->args[0].kind == IrOperand::Temp && ad->args[0].id == bd->args[0].id && disjoint(ad->extra, in.type, bd->extra, memType[m->first]))
keep = true;
}
if (keep) ++m; else mem.erase(m++);
}
if (!in.isVolatile && ((in.args[1].kind == IrOperand::Temp && defCount[in.args[1].id] == 1) || in.args[1].isConst())) { mem[addr] = in.args[1]; memType[addr] = in.type; } else mem.erase(addr);
continue;
}
if (in.op == IrInst::StoreMem) { mem.clear(); continue; }


if (in.isVolatile && in.readsMemory()) mem.clear();
if (in.op == IrInst::LoadMem && in.isVolatile) continue;
if (in.op == IrInst::LoadMem && in.args.size() == 1 && in.args[0].kind == IrOperand::Temp) {
std::map<int, IrOperand>::iterator m = mem.find(in.args[0].id);
if (m != mem.end() && !sameRepresentation(memType[in.args[0].id], in.type)) { mem.erase(m); m = mem.end(); }
if (m != mem.end()) {
const Type* t = in.type;
if (m->second.kind == IrOperand::Temp) {
replaceTempUses(f, in.dst, IrOperand::temp(m->second.id, t));
in.op = IrInst::Nop; in.dst = -1; in.args.clear();
} else {
in.op = m->second.kind == IrOperand::FImm ? IrInst::FConst : IrInst::Const;
in.args.clear();
in.args.push_back(m->second);
in.args[0].type = t;
}
++changes;
} else if (in.dst >= 0) { mem[in.args[0].id] = IrOperand::temp(in.dst, in.type); memType[in.args[0].id] = in.type; }
continue;
}

if (in.op == IrInst::StoreLocal && !in.args.empty() && in.args[0].kind == IrOperand::Local && f.locals[static_cast<size_t>(in.args[0].id)].addressTaken) mem.clear();
if (in.op == IrInst::Call || in.op == IrInst::VCall || in.op == IrInst::Intrinsic || in.op == IrInst::CatchParam ||
in.op == IrInst::CatchEnd || in.op == IrInst::StoreGlobal) mem.clear();
}
}
for (size_t b = 0; b < f.blocks.size(); ++b) {
std::vector<IrInst> kept;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) if (f.blocks[b].insts[i].op != IrInst::Nop) kept.push_back(f.blocks[b].insts[i]);
f.blocks[b].insts.swap(kept);
}

for (size_t b = 0; b < f.blocks.size(); ++b) {
std::vector<IrInst> kept;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) if (f.blocks[b].insts[i].op != IrInst::Nop) kept.push_back(f.blocks[b].insts[i]);
f.blocks[b].insts.swap(kept);
}
return changes;
}

int Optimizer::algebraic(IrFunction& f)
{
int changes = 0;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::Bin || in.args.size() != 2) continue;
IrOperand& x = in.args[0];
IrOperand& y = in.args[1];
const std::string& s = in.sub;
bool yImm = y.kind == IrOperand::Imm, xImm = x.kind == IrOperand::Imm;
IrInst n; n.dst = in.dst; n.line = in.line; n.scope = in.scope; n.type = in.type;
if ((s == "add" || s == "sub" || s == "or" || s == "xor" || s == "shl" || s == "ashr" || s == "lshr") && yImm && y.ival == 0) { n.op = IrInst::Copy; n.args.push_back(x); in = n; ++changes; continue; }
if ((s == "add" || s == "or" || s == "xor") && xImm && x.ival == 0) { n.op = IrInst::Copy; n.args.push_back(y); in = n; ++changes; continue; }
if ((s == "mul" || s == "sdiv" || s == "udiv") && yImm && y.ival == 1) { n.op = IrInst::Copy; n.args.push_back(x); in = n; ++changes; continue; }
if (s == "mul" && xImm && x.ival == 1) { n.op = IrInst::Copy; n.args.push_back(y); in = n; ++changes; continue; }
if ((s == "mul" || s == "and") && ((yImm && y.ival == 0) || (xImm && x.ival == 0))) { n.op = IrInst::Const; n.args.push_back(IrOperand::imm(0, in.type)); in = n; ++changes; continue; }
if ((s == "srem" || s == "urem") && yImm && y.ival == 1) { n.op = IrInst::Const; n.args.push_back(IrOperand::imm(0, in.type)); in = n; ++changes; continue; }
if (s == "sub" && x.kind == IrOperand::Temp && y.kind == IrOperand::Temp && x.id == y.id) { n.op = IrInst::Const; n.args.push_back(IrOperand::imm(0, in.type)); in = n; ++changes; continue; }
if (s == "mul" && yImm && isPow2(y.ival) && y.ival > 1) { in.sub = "shl"; y.ival = log2of(y.ival); ++changes; continue; }
if (s == "mul" && xImm && isPow2(x.ival) && x.ival > 1) { in.sub = "shl"; long k = log2of(x.ival); x = y; y = IrOperand::imm(k, in.type); ++changes; continue; }
if (s == "udiv" && yImm && isPow2(y.ival) && y.ival > 1) { in.sub = "lshr"; y.ival = log2of(y.ival); ++changes; continue; }
if (s == "urem" && yImm && isPow2(y.ival) && y.ival > 1) { in.sub = "and"; y.ival = y.ival - 1; ++changes; continue; }


if ((s == "fmul" || s == "fdiv") && y.kind == IrOperand::FImm && y.fval == 1.0) { n.op = IrInst::Copy; n.args.push_back(x); in = n; ++changes; continue; }
if ((s == "fadd" || s == "fsub") && y.kind == IrOperand::FImm && y.fval == 0.0 && signBit(y.fval) == (s == "fadd")) { n.op = IrInst::Copy; n.args.push_back(x); in = n; ++changes; continue; }
}
return changes;
}

int Optimizer::localCse(IrFunction& f)
{
int changes = 0;
for (size_t b = 0; b < f.blocks.size(); ++b) {
std::map<std::string, int> seen;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if (!in.pure() || in.dst < 0 || in.op == IrInst::Copy) continue;
if (in.op == IrInst::Const || in.op == IrInst::FConst || in.op == IrInst::StrConst) continue;
std::string key = instKey(in);
std::map<std::string, int>::iterator it = seen.find(key);
if (it == seen.end()) { seen[key] = in.dst; continue; }
IrInst n; n.op = IrInst::Copy; n.dst = in.dst; n.type = in.type; n.line = in.line; n.scope = in.scope;
n.args.push_back(IrOperand::temp(it->second, in.type));
in = n;
++changes;
}
}
return changes;
}

int Optimizer::deadCode(IrFunction& f)
{
int changes = 0;
for (;;) {
std::map<int, int> uses;
countUses(f, uses);
int removed = 0;
for (size_t b = 0; b < f.blocks.size(); ++b) {
std::vector<IrInst> kept;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
bool dead = in.dst >= 0 && uses[in.dst] == 0 && (in.pure() || (in.readsMemory() && !in.isVolatile));
if (in.op == IrInst::Nop) dead = true;
if (dead) ++removed; else kept.push_back(in);
}
f.blocks[b].insts.swap(kept);
}
changes += removed;
if (!removed) break;
}
return changes;
}

int Optimizer::deadStores(IrFunction& f)
{
int changes = 0;

std::vector<bool> loaded(f.locals.size(), false);
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if ((in.op == IrInst::LoadLocal || in.op == IrInst::AddrLocal) && !in.args.empty() && in.args[0].kind == IrOperand::Local) loaded[static_cast<size_t>(in.args[0].id)] = true;
}

std::vector<int> stores;
if (f.debugType != 0) {
stores.assign(f.locals.size(), 0);
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op == IrInst::StoreLocal && in.args.size() == 2 && in.args[0].kind == IrOperand::Local && in.args[0].id >= 0 &&
static_cast<size_t>(in.args[0].id) < stores.size()) ++stores[static_cast<size_t>(in.args[0].id)];
}
}
for (size_t b = 0; b < f.blocks.size(); ++b) {
std::vector<IrInst> kept;
std::map<int, size_t> lastStore;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op == IrInst::StoreLocal && in.args.size() == 2 && in.args[0].kind == IrOperand::Local) {
int local = in.args[0].id;
if (!loaded[static_cast<size_t>(local)] && !f.locals[static_cast<size_t>(local)].addressTaken) {





const IrLocal& l = f.locals[static_cast<size_t>(local)];
if (!stores.empty() && l.source && !l.staleStores && stores[static_cast<size_t>(local)] == 1 && in.args[1].kind == IrOperand::Temp &&
(!l.isParam || in.scope == -1) && !f.debugTemps.count(local)) {
IrDebugTemp d;
d.temp = in.args[1].id;
d.exact = i > 0 && f.blocks[b].insts[i - 1].dst == d.temp;
f.debugTemps[local] = d;
}
IrInst gone = in; f.removeStore(gone); ++changes; continue;
}
std::map<int, size_t>::iterator ls = lastStore.find(local);
if (ls != lastStore.end() && !f.locals[static_cast<size_t>(local)].addressTaken) { f.removeStore(kept[ls->second]); ++changes; }
lastStore[local] = kept.size();
kept.push_back(in);
continue;
}
if (in.op == IrInst::LoadLocal && !in.args.empty()) lastStore.erase(in.args[0].id);
if (in.op == IrInst::AddrLocal && !in.args.empty()) lastStore.erase(in.args[0].id);
if (in.op == IrInst::Call || in.op == IrInst::VCall || in.op == IrInst::Intrinsic || in.isTerminator()) lastStore.clear();
kept.push_back(in);
}
std::vector<IrInst> clean;
for (size_t i = 0; i < kept.size(); ++i) if (kept[i].op != IrInst::Nop) clean.push_back(kept[i]);
f.blocks[b].insts.swap(clean);
}
return changes;
}

int Optimizer::simplifyCfg(IrFunction& f)
{
int changes = 0;
f.computeCfg();



for (size_t b = 0; b < f.blocks.size(); ++b) {
const std::vector<int>& preds = f.blocks[b].preds;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& phi = f.blocks[b].insts[i];
if (phi.op != IrInst::Phi) break;
std::vector<IrOperand> live;
for (size_t x = 0; x + 1 < phi.args.size(); x += 2)
if (phi.args[x + 1].kind != IrOperand::Block || std::find(preds.begin(), preds.end(), phi.args[x + 1].id) != preds.end()) { live.push_back(phi.args[x]); live.push_back(phi.args[x + 1]); }
if (live.size() != phi.args.size()) { phi.args.swap(live); ++changes; }
}
}

for (size_t b = 0; b < f.blocks.size(); ++b) {
if (f.blocks[b].insts.empty()) continue;
IrInst& last = f.blocks[b].insts.back();
if (last.op == IrInst::CondBr && last.args.size() == 3 && last.args[1].id == last.args[2].id) {
IrOperand t = last.args[1];
last.op = IrInst::Br; last.args.clear(); last.args.push_back(t);
++changes;
}
}


for (size_t b = 1; b < f.blocks.size(); ++b) {
const IrBlock& blk = f.blocks[b];
if (blk.insts.size() != 1 || blk.insts[0].op != IrInst::Br) continue;
int target = blk.insts[0].args[0].id;
if (target == static_cast<int>(b)) continue;
const IrBlock& tb = f.blocks[static_cast<size_t>(target)];
if (!tb.insts.empty() && tb.insts[0].op == IrInst::Phi) continue;
for (size_t p = 0; p < f.blocks.size(); ++p)
for (size_t i = 0; i < f.blocks[p].insts.size(); ++i) {
IrInst& in = f.blocks[p].insts[i];
if (in.op != IrInst::Br && in.op != IrInst::CondBr && in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Block && in.args[a].id == static_cast<int>(b)) { in.args[a].id = target; ++changes; }
}
}
f.computeCfg();

std::vector<bool> reach(f.blocks.size(), false);
std::vector<int> work;
work.push_back(0);
reach[0] = true;
while (!work.empty()) {
int x = work.back(); work.pop_back();
const std::vector<int>& succs = f.blocks[static_cast<size_t>(x)].succs;
for (size_t s = 0; s < succs.size(); ++s)
if (succs[s] >= 0 && static_cast<size_t>(succs[s]) < reach.size() && !reach[static_cast<size_t>(succs[s])]) { reach[static_cast<size_t>(succs[s])] = true; work.push_back(succs[s]); }
}

for (size_t a = 0; a < f.blocks.size(); ++a) {
if (!reach[a] || f.blocks[a].insts.empty()) continue;
IrInst& last = f.blocks[a].insts.back();
if (last.op != IrInst::Br) continue;
int bId = last.args[0].id;
if (bId == static_cast<int>(a) || bId == 0) continue;
IrBlock& bb = f.blocks[static_cast<size_t>(bId)];
if (bb.preds.size() != 1 || bb.preds[0] != static_cast<int>(a)) continue;
bool hasCatch = !bb.insts.empty() && bb.insts[0].op == IrInst::CatchParam;
if (hasCatch) continue;
bool hasPhi = !bb.insts.empty() && bb.insts[0].op == IrInst::Phi;
if (hasPhi) continue;
f.blocks[a].insts.pop_back();
f.blocks[a].insts.insert(f.blocks[a].insts.end(), bb.insts.begin(), bb.insts.end());
bb.insts.clear();

for (size_t s = 0; s < bb.succs.size(); ++s) {
IrBlock& sb = f.blocks[static_cast<size_t>(bb.succs[s])];
for (size_t i = 0; i < sb.insts.size(); ++i) {
IrInst& phi = sb.insts[i];
if (phi.op != IrInst::Phi) break;
for (size_t x = 1; x < phi.args.size(); x += 2) if (phi.args[x].kind == IrOperand::Block && phi.args[x].id == bId) phi.args[x].id = static_cast<int>(a);
}
}
reach[static_cast<size_t>(bId)] = false;
++changes;
f.computeCfg();

--a;
}

changes += eraseBlocks(f, reach);
f.computeCfg();
return changes;
}

int Optimizer::removeDeadRegions(IrFunction& f)
{
const size_t n = f.blocks.size();

std::map<long, std::vector<int> > handlersOf;
long unwindId = -1;
for (size_t b = 0; b < n; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::TryBegin) continue;
if (in.sub == "unwind") unwindId = in.extra;
for (size_t a = 0; a < in.args.size(); ++a) if (in.args[a].kind == IrOperand::Block) handlersOf[in.extra].push_back(in.args[a].id);
}
if (handlersOf.empty()) return 0;


std::vector<int> flagIndex(f.locals.size(), -1);
int nFlags = 0;
for (size_t l = 0; l < f.locals.size(); ++l)
if (f.locals[l].ehFlag) flagIndex[l] = nFlags++;
std::map<int, long> constOf;
std::map<int, int> defs;
countDefs(f, defs);
for (size_t b = 0; b < n; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op == IrInst::Const && in.dst >= 0 && !in.args.empty() && in.args[0].kind == IrOperand::Imm && defs[in.dst] == 1) constOf[in.dst] = in.args[0].ival;
if (in.op == IrInst::AddrLocal && !in.args.empty() && in.args[0].kind == IrOperand::Local && in.args[0].id >= 0 &&
static_cast<size_t>(in.args[0].id) < flagIndex.size() && flagIndex[static_cast<size_t>(in.args[0].id)] >= 0) return 0;
}




std::vector<std::vector<bool> > maySet(n);
std::vector<std::vector<long> > regionIn(n);
std::vector<bool> reached(n, false), queued(n, false);
std::vector<int> work;
maySet[0].assign(static_cast<size_t>(nFlags), true);
reached[0] = true; queued[0] = true;
work.push_back(0);
bool ok = true, unwindNeeded = false;
while (!work.empty() && ok) {
const int b = work.back(); work.pop_back();
queued[static_cast<size_t>(b)] = false;
std::vector<bool> state = maySet[static_cast<size_t>(b)];
std::vector<long> regions = regionIn[static_cast<size_t>(b)];
const IrBlock& blk = f.blocks[static_cast<size_t>(b)];
for (size_t i = 0; i < blk.insts.size() && ok; ++i) {
const IrInst& in = blk.insts[i];
if (in.op == IrInst::TryBegin) { regions.push_back(in.extra); continue; }
if (in.op == IrInst::TryEnd) { if (regions.empty() || regions.back() != in.extra) ok = false; else regions.pop_back(); continue; }
if (in.op == IrInst::StoreLocal && in.args.size() == 2 && in.args[0].kind == IrOperand::Local &&
in.args[0].id >= 0 && static_cast<size_t>(in.args[0].id) < flagIndex.size() && flagIndex[static_cast<size_t>(in.args[0].id)] >= 0) {
bool set = true;
if (in.args[1].kind == IrOperand::Imm) set = in.args[1].ival != 0;
else if (in.args[1].kind == IrOperand::Temp) { std::map<int, long>::const_iterator c = constOf.find(in.args[1].id); if (c != constOf.end()) set = c->second != 0; }
state[static_cast<size_t>(flagIndex[static_cast<size_t>(in.args[0].id)])] = set;
continue;
}
std::vector<int> targets;
std::vector<std::vector<long> > targetRegions;
if (in.mayThrow()) {
bool any = false;
for (size_t k = 0; k < state.size(); ++k) if (state[k]) { any = true; break; }
if (any && unwindId >= 0 && std::find(regions.begin(), regions.end(), unwindId) != regions.end()) unwindNeeded = true;
for (size_t r = 0; r < regions.size(); ++r) {
const std::vector<int>& hs = handlersOf[regions[r]];
const std::vector<long> around(regions.begin(), regions.begin() + static_cast<std::vector<long>::difference_type>(r));
for (size_t h = 0; h < hs.size(); ++h) { targets.push_back(hs[h]); targetRegions.push_back(around); }
}
}
if (in.op == IrInst::Br || in.op == IrInst::CondBr)
for (size_t a = 0; a < in.args.size(); ++a) if (in.args[a].kind == IrOperand::Block) { targets.push_back(in.args[a].id); targetRegions.push_back(regions); }
for (size_t t = 0; t < targets.size() && ok; ++t) {
const int h = targets[t];
if (h < 0 || static_cast<size_t>(h) >= n) { ok = false; break; }
const size_t hs = static_cast<size_t>(h);
if (!reached[hs]) { reached[hs] = true; maySet[hs] = state; regionIn[hs] = targetRegions[t]; }
else {
if (regionIn[hs] != targetRegions[t]) { ok = false; break; }
bool grew = false;
for (size_t k = 0; k < state.size(); ++k) if (state[k] && !maySet[hs][k]) { maySet[hs][k] = true; grew = true; }
if (!grew) continue;
}
if (!queued[hs]) { queued[hs] = true; work.push_back(h); }
}
}
}
if (!ok) return 0;



std::set<long> dead;
for (std::map<long, std::vector<int> >::const_iterator r = handlersOf.begin(); r != handlersOf.end(); ++r) {
bool anyReached = false;
for (size_t h = 0; h < r->second.size(); ++h)
if (r->second[h] >= 0 && static_cast<size_t>(r->second[h]) < n && reached[static_cast<size_t>(r->second[h])]) anyReached = true;
if (!anyReached || (r->first == unwindId && !unwindNeeded)) dead.insert(r->first);
}
if (dead.empty()) return 0;
for (size_t b = 0; b < n; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if ((in.op == IrInst::TryBegin || in.op == IrInst::TryEnd) && dead.count(in.extra)) { in.op = IrInst::Nop; in.args.clear(); in.sub.clear(); }
}

std::vector<bool> keep(n, false);
std::vector<int> stack;
stack.push_back(0);
keep[0] = true;
while (!stack.empty()) {
const int b = stack.back(); stack.pop_back();
const IrBlock& blk = f.blocks[static_cast<size_t>(b)];
for (size_t i = 0; i < blk.insts.size(); ++i) {
const IrInst& in = blk.insts[i];
if (in.op != IrInst::Br && in.op != IrInst::CondBr && in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a) {
const IrOperand& o = in.args[a];
if (o.kind == IrOperand::Block && o.id >= 0 && static_cast<size_t>(o.id) < n && !keep[static_cast<size_t>(o.id)]) { keep[static_cast<size_t>(o.id)] = true; stack.push_back(o.id); }
}
}
}
eraseBlocks(f, keep);
const int removed = static_cast<int>(dead.size());
if (unwindId >= 0 && dead.count(unwindId)) {

std::vector<int> reads(f.locals.size(), 0);
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if ((in.op == IrInst::LoadLocal || in.op == IrInst::AddrLocal) && !in.args.empty() && in.args[0].kind == IrOperand::Local &&
in.args[0].id >= 0 && static_cast<size_t>(in.args[0].id) < reads.size()) ++reads[static_cast<size_t>(in.args[0].id)];
}
std::set<int> freed;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::StoreLocal || in.args.size() != 2 || in.args[0].kind != IrOperand::Local) continue;
const int l = in.args[0].id;
if (l < 0 || static_cast<size_t>(l) >= flagIndex.size() || flagIndex[static_cast<size_t>(l)] < 0 || reads[static_cast<size_t>(l)] != 0) continue;
if (in.args[1].kind == IrOperand::Temp) freed.insert(in.args[1].id);
f.removeStore(in);
}
if (!freed.empty()) {
std::map<int, int> uses;
countUses(f, uses);
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst& in = f.blocks[b].insts[i];
if (in.op == IrInst::Const && in.dst >= 0 && freed.count(in.dst) && uses[in.dst] == 0) { in.op = IrInst::Nop; in.args.clear(); in.dst = -1; }
}
}
}
f.hasTry = false;
for (size_t b = 0; b < f.blocks.size() && !f.hasTry; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) if (f.blocks[b].insts[i].op == IrInst::TryBegin) { f.hasTry = true; break; }
f.computeCfg();
return removed;
}

namespace {

bool isFloatingType(const Type* t) { return t && (t->kind == Type::Float || t->kind == Type::Double); }




bool dereferenceable(const IrFunction& f, const IrOperand& o, const std::map<int, IrInst>& defs, const std::vector<int>& idom, int at, long from, long to, int depth)
{
if (o.kind != IrOperand::Temp || depth > 8) return false;
std::map<int, IrInst>::const_iterator d = defs.find(o.id);
if (d == defs.end()) return false;
const IrInst& in = d->second;
if (in.op == IrInst::AddrField || in.op == IrInst::Copy) {
const long by = in.op == IrInst::AddrField ? in.extra : 0;
return !in.args.empty() && dereferenceable(f, in.args[0], defs, idom, at, from + by, to + by, depth + 1);
}
if (in.op == IrInst::AddrLocal) return !in.args.empty() && from + in.extra >= 0 && to + in.extra <= f.locals[static_cast<size_t>(in.args[0].id)].size;
if (in.op == IrInst::LoadLocal && !in.args.empty() && in.args[0].kind == IrOperand::Local) {
const int id = in.args[0].id;
const IrLocal& l = f.locals[static_cast<size_t>(id)];
if (l.isParam) return (l.isThis || l.nonNull || (l.type && l.type->kind == Type::Reference)) && from >= 0 && to <= l.pointee;



if (l.addressTaken) return false;
const IrOperand* value = 0;
int stores = 0, where = -1;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& s = f.blocks[b].insts[i];
if (s.op == IrInst::StoreLocal && s.args.size() == 2 && s.args[0].kind == IrOperand::Local && s.args[0].id == id) { ++stores; value = &s.args[1]; where = static_cast<int>(b); }
}
if (stores != 1 || !Optimizer::dominates(idom, where, at)) return false;
if (where != at) {
const std::vector<IrInst>& insts = f.blocks[static_cast<size_t>(where)].insts;
for (size_t i = 0; i < insts.size(); ++i) if (insts[i].op == IrInst::TryBegin) return false;
}
return dereferenceable(f, *value, defs, idom, at, from, to, depth + 1);
}
return false;
}

}

int Optimizer::licm(IrFunction& f)
{
int changes = 0;



const bool typeRule = m_level >= 3;
f.computeCfg();
std::vector<LoopInfo> loops;
naturalLoops(f, loops);
std::vector<int> idom;
dominators(f, idom);


std::map<int, IrInst> defs;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i)
if (f.blocks[b].insts[i].dst >= 0) {
const int d = f.blocks[b].insts[i].dst;
if (defs.count(d)) defs[d] = IrInst();
else defs[d] = f.blocks[b].insts[i];
}
for (size_t L = 0; L < loops.size(); ++L) {
LoopInfo& loop = loops[L];
std::set<int> inLoop(loop.blocks.begin(), loop.blocks.end());

std::set<int> loopTemps;
std::set<int> modifiedLocals;
bool hasCall = false;
bool onlyFloatStores = true;
bool floatStores = false;
bool volatileReads = false;
for (size_t k = 0; k < loop.blocks.size(); ++k) {
const IrBlock& blk = f.blocks[static_cast<size_t>(loop.blocks[k])];
for (size_t i = 0; i < blk.insts.size(); ++i) {
const IrInst& in = blk.insts[i];
if (in.dst >= 0) loopTemps.insert(in.dst);
if (in.isVolatile && in.readsMemory()) volatileReads = true;
if ((in.op == IrInst::StoreLocal || in.op == IrInst::AddrLocal) && !in.args.empty() && in.args[0].kind == IrOperand::Local) modifiedLocals.insert(in.args[0].id);
if (in.op == IrInst::Call || in.op == IrInst::VCall || in.op == IrInst::Intrinsic || in.op == IrInst::Throw || in.op == IrInst::TryBegin ||
in.op == IrInst::TryEnd || in.op == IrInst::CatchParam || in.op == IrInst::CatchEnd) hasCall = true;
if (in.op == IrInst::StoreMem || in.op == IrInst::StoreGlobal ||
(in.op == IrInst::StoreLocal && !in.args.empty() && in.args[0].kind == IrOperand::Local && f.locals[static_cast<size_t>(in.args[0].id)].addressTaken)) {
if (isFloatingType(in.type)) floatStores = true; else onlyFloatStores = false;
}
}
}

const IrBlock& header = f.blocks[static_cast<size_t>(loop.header)];
std::vector<int> outside;
for (size_t p = 0; p < header.preds.size(); ++p) if (!inLoop.count(header.preds[p])) outside.push_back(header.preds[p]);
if (outside.size() != 1) continue;
int pre = outside[0];
IrBlock& preBlock = f.blocks[static_cast<size_t>(pre)];
if (preBlock.insts.empty() || preBlock.insts.back().op != IrInst::Br) continue;

bool progress = true;
while (progress) {
progress = false;
for (size_t k = 0; k < loop.blocks.size(); ++k) {
IrBlock& blk = f.blocks[static_cast<size_t>(loop.blocks[k])];
for (size_t i = 0; i < blk.insts.size(); ++i) {
IrInst& in = blk.insts[i];


bool candidate = in.pure() && !in.mayTrap() && in.dst >= 0 && in.op != IrInst::Copy && in.op != IrInst::Phi;
if (in.op == IrInst::LoadLocal && !in.args.empty() && in.args[0].kind == IrOperand::Local && !modifiedLocals.count(in.args[0].id) &&
!f.locals[static_cast<size_t>(in.args[0].id)].addressTaken && !hasCall) candidate = true;


if (in.op == IrInst::LoadMem && !in.isVolatile && !volatileReads && (!floatStores || (typeRule && in.ownMember && !f.punsFloat)) && in.dst >= 0 && !hasCall && onlyFloatStores && in.type && !isFloatingType(in.type) &&
!in.args.empty() &&
dereferenceable(f, in.args[0], defs, idom, pre, 0, in.type->builtinSize() > 0 ? in.type->builtinSize() : 8, 0)) candidate = true;
if (!candidate) continue;
bool invariant = true;
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Temp && loopTemps.count(in.args[a].id)) { invariant = false; break; }
if (!invariant) continue;
IrInst moved = in;
preBlock.insts.insert(preBlock.insts.end() - 1, moved);
blk.insts.erase(blk.insts.begin() + static_cast<long>(i));
loopTemps.erase(moved.dst);
++changes;
progress = true;
--i;
}
}
}
}
return changes;
}

namespace {





int loweredSize(const IrFunction& g)
{
int n = 0;
for (size_t b = 0; b < g.blocks.size(); ++b)
for (size_t i = 0; i < g.blocks[b].insts.size(); ++i) {
const IrInst& in = g.blocks[b].insts[i];
switch (in.op) {
case IrInst::Nop: case IrInst::Phi: case IrInst::Br: case IrInst::AddrField: break;
case IrInst::LoadLocal: case IrInst::StoreLocal:
if (in.args.empty() || in.args[0].kind != IrOperand::Local || !promotableLocal(g, in.args[0].id)) ++n;
break;
case IrInst::Call: case IrInst::VCall: n += 1 + static_cast<int>(in.args.size()); break;
default: ++n; break;
}
}
return n;
}





bool forwardsToOneCall(const IrFunction& g)
{
int calls = 0;
size_t callArgs = 0;
for (size_t b = 0; b < g.blocks.size(); ++b)
for (size_t i = 0; i < g.blocks[b].insts.size(); ++i) {
const IrInst& in = g.blocks[b].insts[i];
switch (in.op) {
case IrInst::Nop: case IrInst::Phi: case IrInst::Br: case IrInst::Ret: break;
case IrInst::LoadLocal:
if (in.args.empty() || in.args[0].kind != IrOperand::Local || !promotableLocal(g, in.args[0].id)) return false;
break;
case IrInst::Call: ++calls; callArgs = in.args.size(); break;
default: return false;
}
}
return calls == 1 && callArgs <= static_cast<size_t>(g.paramCount) + 1;
}

}

int Optimizer::inlineCalls(IrFunction& f, int maxInsts, int maxInstsInLoop)
{


const int growthLimit = f.instCount() * 4 + 400;
const int maxPerCaller = 200;

f.computeCfg();
std::vector<LoopInfo> loops;
naturalLoops(f, loops);
std::vector<bool> inLoop(f.blocks.size(), false);
for (size_t L = 0; L < loops.size(); ++L)
for (size_t k = 0; k < loops[L].blocks.size(); ++k) inLoop[static_cast<size_t>(loops[L].blocks[k])] = true;


std::vector<bool> onPath(f.blocks.size(), false);
{
std::vector<int> work;
if (!f.blocks.empty()) { onPath[0] = true; work.push_back(0); }
while (!work.empty()) {
const IrBlock& pb = f.blocks[static_cast<size_t>(work.back())];
work.pop_back();
for (size_t i = 0; i < pb.insts.size(); ++i) {
const IrInst& in = pb.insts[i];
if (in.op != IrInst::Br && in.op != IrInst::CondBr) continue;
for (size_t a = 0; a < in.args.size(); ++a) {
const IrOperand& o = in.args[a];
if (o.kind == IrOperand::Block && o.id >= 0 && static_cast<size_t>(o.id) < onPath.size() && !onPath[static_cast<size_t>(o.id)]) { onPath[static_cast<size_t>(o.id)] = true; work.push_back(o.id); }
}
}
}
}
int changes = 0;
for (size_t b = 0; b < f.blocks.size(); ++b) {
if (b < onPath.size() && !onPath[b]) continue;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
IrInst call = f.blocks[b].insts[i];
if (call.op != IrInst::Call) continue;
std::map<std::string, IrFunction*>::const_iterator it = m_functions.find(call.sub);
if (it == m_functions.end()) continue;
const IrFunction& g = *it->second;
if (g.replaceable) continue;
if (g.keepsFrame) continue;
const bool hot = b < inLoop.size() && inLoop[b];
if (&g == &f || g.name == f.name || g.hasTry || (loweredSize(g) > (hot ? maxInstsInLoop : maxInsts) && !forwardsToOneCall(g))) continue;
if (changes >= maxPerCaller || f.instCount() + g.instCount() > growthLimit) continue;
if (g.blocks.empty()) continue;
bool hasUnreachable = false;
for (size_t gb = 0; gb < g.blocks.size() && !hasUnreachable; ++gb)
for (size_t gi = 0; gi < g.blocks[gb].insts.size(); ++gi)
if (g.blocks[gb].insts[gi].op == IrInst::Unreachable || g.blocks[gb].insts[gi].op == IrInst::CatchParam) { hasUnreachable = true; break; }
if (hasUnreachable) continue;
if (static_cast<int>(call.args.size()) != g.paramCount) continue;


IrBlock& caller = f.blocks[b];
std::vector<IrInst> tail(caller.insts.begin() + static_cast<long>(i + 1), caller.insts.end());
caller.insts.erase(caller.insts.begin() + static_cast<long>(i), caller.insts.end());
int contId = f.newBlock("inline.cont " + g.name);

f.blocks[static_cast<size_t>(contId)].insts = tail;


int localBase = static_cast<int>(f.locals.size());



for (size_t l = 0; l < g.locals.size(); ++l) { IrLocal nl = g.locals[l]; nl.name = g.name + "." + nl.name; nl.isParam = false; nl.isThis = false; nl.source = false; nl.block = 0; nl.debugType = 0; nl.debugParam = -1; nl.byAddress = false; nl.staleStores = false; nl.promoted = false; f.locals.push_back(nl); }
int resultLocal = -1;
if (call.dst >= 0) { IrLocal rl; rl.name = g.name + ".result"; rl.type = call.type; rl.size = 8; rl.align = 8; f.locals.push_back(rl); resultLocal = static_cast<int>(f.locals.size() - 1); }

for (size_t a = 0; a < call.args.size(); ++a) {
IrInst st; st.op = IrInst::StoreLocal; st.type = g.locals[a].type; st.line = call.line; st.scope = call.scope;
st.args.push_back(IrOperand::local(localBase + static_cast<int>(a), g.locals[a].type));
st.args.push_back(call.args[a]);
f.blocks[b].insts.push_back(st);
}

int blockBase = static_cast<int>(f.blocks.size());
int tempBase = f.nextTemp;
int maxTemp = 0;
for (std::map<int, const Type*>::const_iterator t = g.tempTypes.begin(); t != g.tempTypes.end(); ++t) if (t->first > maxTemp) maxTemp = t->first;
f.nextTemp += maxTemp + 1;
for (size_t gb = 0; gb < g.blocks.size(); ++gb) {
int nb = f.newBlock("inline " + g.name + " " + g.blocks[gb].label);
IrBlock& dst = f.blocks[static_cast<size_t>(nb)];
for (size_t gi = 0; gi < g.blocks[gb].insts.size(); ++gi) {
IrInst in = g.blocks[gb].insts[gi];
if (in.dst >= 0) { f.tempTypes[tempBase + in.dst] = in.type; in.dst = tempBase + in.dst; }
for (size_t a = 0; a < in.args.size(); ++a) {
IrOperand& o = in.args[a];
if (o.kind == IrOperand::Temp) o.id += tempBase;
else if (o.kind == IrOperand::Local) o.id += localBase;
else if (o.kind == IrOperand::Block) o.id += blockBase;
}


in.line = call.line;
in.scope = call.scope;
if (in.op == IrInst::Ret) {
if (resultLocal >= 0 && !in.args.empty()) {
IrInst st; st.op = IrInst::StoreLocal; st.type = call.type; st.line = call.line; st.scope = call.scope;
st.args.push_back(IrOperand::local(resultLocal, call.type));
st.args.push_back(in.args[0]);
dst.insts.push_back(st);
}
IrInst br; br.op = IrInst::Br; br.line = call.line; br.scope = call.scope; br.args.push_back(IrOperand::block(contId));
dst.insts.push_back(br);
continue;
}
dst.insts.push_back(in);
}
}
if (g.punsFloat) f.punsFloat = true;

IrInst jmp; jmp.op = IrInst::Br; jmp.line = call.line; jmp.scope = call.scope; jmp.args.push_back(IrOperand::block(blockBase));
f.blocks[b].insts.push_back(jmp);
if (resultLocal >= 0) {
IrInst ld; ld.op = IrInst::LoadLocal; ld.dst = call.dst; ld.type = call.type; ld.line = call.line; ld.scope = call.scope;
ld.args.push_back(IrOperand::local(resultLocal, call.type));
f.blocks[static_cast<size_t>(contId)].insts.insert(f.blocks[static_cast<size_t>(contId)].insts.begin(), ld);
}
inLoop.resize(f.blocks.size(), hot);
++changes;
++m_inlined;
break;
}
}
if (changes) f.computeCfg();
return changes;
}

namespace {


bool usedOutside(const IrFunction& f, const std::set<int>& inside)
{
std::set<int> temps;
for (std::set<int>::const_iterator b = inside.begin(); b != inside.end(); ++b) {
const std::vector<IrInst>& insts = f.blocks[static_cast<size_t>(*b)].insts;
for (size_t i = 0; i < insts.size(); ++i) if (insts[i].dst >= 0) temps.insert(insts[i].dst);
}
for (size_t b = 0; b < f.blocks.size(); ++b) {
if (inside.count(static_cast<int>(b))) continue;
const std::vector<IrInst>& insts = f.blocks[b].insts;
for (size_t i = 0; i < insts.size(); ++i)
for (size_t a = 0; a < insts[i].args.size(); ++a)
if (insts[i].args[a].kind == IrOperand::Temp && temps.count(insts[i].args[a].id)) return true;
}
return false;
}

}













int Optimizer::unrollLoops(IrFunction& f, int maxTrip, int maxBody)
{
int changes = 0;
f.computeCfg();
std::vector<LoopInfo> loops;
naturalLoops(f, loops);
for (size_t L = 0; L < loops.size(); ++L) {
const LoopInfo& loop = loops[L];
std::set<int> inLoop(loop.blocks.begin(), loop.blocks.end());
const IrBlock& header = f.blocks[static_cast<size_t>(loop.header)];
if (header.insts.empty() || header.insts.back().op != IrInst::CondBr) continue;
const IrInst& cbr = header.insts.back();
int exitBlock = inLoop.count(cbr.args[1].id) ? cbr.args[2].id : cbr.args[1].id;
int bodyEntry = inLoop.count(cbr.args[1].id) ? cbr.args[1].id : cbr.args[2].id;
if (inLoop.count(exitBlock)) continue;

int condTemp = cbr.args[0].id;
const IrInst* cmp = 0;
for (size_t i = 0; i < header.insts.size(); ++i) if (header.insts[i].dst == condTemp) cmp = &header.insts[i];
if (!cmp || cmp->op != IrInst::Cmp || cmp->args.size() != 2 || cmp->args[1].kind != IrOperand::Imm || cmp->args[0].kind != IrOperand::Temp) continue;
const IrInst* ld = 0;
for (size_t i = 0; i < header.insts.size(); ++i) if (header.insts[i].dst == cmp->args[0].id) ld = &header.insts[i];
if (!ld || ld->op != IrInst::LoadLocal) continue;
bool plainHeader = true;
for (size_t i = 0; i + 1 < header.insts.size() && plainHeader; ++i) {
const IrInst& in = header.insts[i];
if (in.op != IrInst::Nop && (in.isVolatile || (!in.pure() && !in.readsMemory()))) plainHeader = false;
}
int latches = 0;
for (size_t p = 0; p < header.preds.size(); ++p) if (inLoop.count(header.preds[p])) ++latches;
const IrBlock& latch = f.blocks[static_cast<size_t>(loop.latch)];
if (!plainHeader || latches != 1 || loop.latch == loop.header || latch.insts.empty() || latch.insts.back().op != IrInst::Br) continue;
int ivar = ld->args[0].id;
if (f.locals[static_cast<size_t>(ivar)].addressTaken) continue;
long limit = cmp->args[1].ival;
std::string rel = cmp->sub;
bool trueIsBody = (cbr.args[1].id == bodyEntry);

int stores = 0; long step = 0; int bodyInsts = 0;
for (size_t k = 0; k < loop.blocks.size(); ++k) {
const IrBlock& blk = f.blocks[static_cast<size_t>(loop.blocks[k])];
bodyInsts += static_cast<int>(blk.insts.size());
for (size_t i = 0; i < blk.insts.size(); ++i) {
const IrInst& in = blk.insts[i];
if (in.op == IrInst::Call || in.op == IrInst::VCall || in.op == IrInst::Intrinsic || in.op == IrInst::TryBegin || in.op == IrInst::TryEnd ||
in.op == IrInst::CatchParam || in.op == IrInst::CatchEnd || in.op == IrInst::Throw || in.op == IrInst::Phi) { stores = 99; break; }
if (in.op == IrInst::StoreLocal && in.args[0].id == ivar) {
++stores;
if (loop.blocks[k] != loop.latch) { stores = 99; break; }
if (in.args[1].kind != IrOperand::Temp) { stores = 99; break; }
const IrInst* add = 0;
for (size_t j = 0; j < blk.insts.size(); ++j) if (blk.insts[j].dst == in.args[1].id) add = &blk.insts[j];
if (!add || add->op != IrInst::Bin || add->sub != "add" || add->args[1].kind != IrOperand::Imm || add->args[0].kind != IrOperand::Temp) { stores = 99; break; }
const IrInst* l2 = 0;
for (size_t j = 0; j < blk.insts.size(); ++j) if (blk.insts[j].dst == add->args[0].id) l2 = &blk.insts[j];
if (!l2 || l2->op != IrInst::LoadLocal || l2->args[0].id != ivar) { stores = 99; break; }
step = add->args[1].ival;
}
}
}
if (stores != 1 || step <= 0 || bodyInsts > maxBody) continue;

std::vector<int> outside;
for (size_t p = 0; p < header.preds.size(); ++p) if (!inLoop.count(header.preds[p])) outside.push_back(header.preds[p]);
if (outside.size() != 1) continue;
int pre = outside[0];
long start = 0; bool haveStart = false;
for (size_t i = 0; i < f.blocks[static_cast<size_t>(pre)].insts.size(); ++i) {
const IrInst& in = f.blocks[static_cast<size_t>(pre)].insts[i];
if (in.op == IrInst::StoreLocal && in.args[0].id == ivar) { haveStart = in.args[1].kind == IrOperand::Imm; start = in.args[1].ival; }
if ((in.op == IrInst::LoadLocal || in.op == IrInst::AddrLocal) && in.args[0].id == ivar) haveStart = false;
}
if (!haveStart) continue;
if (f.blocks[static_cast<size_t>(pre)].insts.back().op != IrInst::Br) continue;

if ((rel == "ult" || rel == "ule") && (start < 0 || limit < 0)) continue;
const int64 distance = static_cast<int64>(limit) - start;
int64 trip = -1;
if (rel == "slt" || rel == "ult") trip = distance > 0 ? (distance + step - 1) / step : 0;
else if (rel == "sle" || rel == "ule") trip = distance >= 0 ? distance / step + 1 : 0;
else if (rel == "ne") { if (distance >= 0 && distance % step == 0) trip = distance / step; }
if (!trueIsBody) continue;
if (trip < 0 || trip > maxTrip || usedOutside(f, inLoop)) continue;


int prevExit = -1;
int firstCopyHeader = -1;
for (int c = 0; c < static_cast<int>(trip); ++c) {
int blockBase = static_cast<int>(f.blocks.size());
std::map<int, int> blockMap;
for (size_t k = 0; k < loop.blocks.size(); ++k) blockMap[loop.blocks[k]] = blockBase + static_cast<int>(k);
int tempBase = f.nextTemp;
int maxTemp = 0;
std::set<int> loopDefs;
for (size_t k = 0; k < loop.blocks.size(); ++k) {
const IrBlock& blk = f.blocks[static_cast<size_t>(loop.blocks[k])];
for (size_t i = 0; i < blk.insts.size(); ++i) {
if (blk.insts[i].dst > maxTemp) maxTemp = blk.insts[i].dst;
if (blk.insts[i].dst >= 0) loopDefs.insert(blk.insts[i].dst);
}
}
f.nextTemp += maxTemp + 1;
for (size_t k = 0; k < loop.blocks.size(); ++k) {
int src = loop.blocks[k];
int nb = f.newBlock("unroll " + intToString(c + 1) + "/" + intToString(static_cast<int>(trip)) + " " + f.blocks[static_cast<size_t>(src)].label);
IrBlock copy = f.blocks[static_cast<size_t>(src)];
copy.id = nb; copy.succs.clear(); copy.preds.clear();
for (size_t i = 0; i < copy.insts.size(); ++i) {
IrInst& in = copy.insts[i];
if (in.dst >= 0) { f.tempTypes[tempBase + in.dst] = in.type; in.dst += tempBase; }
for (size_t a = 0; a < in.args.size(); ++a) {
IrOperand& o = in.args[a];
if (o.kind == IrOperand::Temp && loopDefs.count(o.id)) o.id += tempBase;
else if (o.kind == IrOperand::Block && blockMap.count(o.id)) o.id = blockMap[o.id];
}
}
f.blocks[static_cast<size_t>(nb)] = copy;
f.blocks[static_cast<size_t>(nb)].label = "unroll " + intToString(c + 1) + "/" + intToString(static_cast<int>(trip)) + " " + f.blocks[static_cast<size_t>(src)].label;
}
int copyHeader = blockMap[loop.header];

IrBlock& ch = f.blocks[static_cast<size_t>(copyHeader)];
IrInst& chLast = ch.insts.back();
int bodyTarget = blockMap.count(bodyEntry) ? blockMap[bodyEntry] : copyHeader;
chLast.op = IrInst::Br; chLast.args.clear(); chLast.args.push_back(IrOperand::block(bodyTarget));

int copyLatch = blockMap[loop.latch];
if (prevExit >= 0) {
IrInst& pl = f.blocks[static_cast<size_t>(prevExit)].insts.back();
for (size_t a = 0; a < pl.args.size(); ++a) if (pl.args[a].kind == IrOperand::Block && pl.args[a].id == firstCopyHeader + 0 && false) {}

for (size_t a = 0; a < pl.args.size(); ++a) if (pl.args[a].kind == IrOperand::Block) pl.args[a].id = copyHeader;
} else {
firstCopyHeader = copyHeader;
}
prevExit = copyLatch;
}

if (prevExit >= 0) {
IrInst& pl = f.blocks[static_cast<size_t>(prevExit)].insts.back();
for (size_t a = 0; a < pl.args.size(); ++a) if (pl.args[a].kind == IrOperand::Block) pl.args[a].id = exitBlock;
}
IrInst& preBr = f.blocks[static_cast<size_t>(pre)].insts.back();
preBr.args[0].id = trip > 0 ? firstCopyHeader : exitBlock;
++changes;
break;
}
if (changes) f.computeCfg();
return changes;
}



int Optimizer::level1(IrFunction& f, std::vector<std::string>& log)
{
int total = 0;
for (int round = 0; round < 6; ++round) {
int c = 0, n;
n = constantFold(f); c += n; if (n) log.push_back("    constant-fold: " + intToString(n));
n = copyPropagation(f); c += n; if (n) log.push_back("    copy-propagation / store-load forwarding: " + intToString(n));
n = algebraic(f); c += n; if (n) log.push_back("    algebraic simplification / strength reduction: " + intToString(n));
n = localCse(f); c += n; if (n) log.push_back("    local CSE: " + intToString(n));
n = deadCode(f); c += n; if (n) log.push_back("    dead code elimination: " + intToString(n));
n = deadStores(f); c += n; if (n) log.push_back("    dead store elimination: " + intToString(n));
n = simplifyCfg(f); c += n; if (n) log.push_back("    branch folding / block merging / unreachable removal: " + intToString(n));
total += c;
if (!c) break;
}
return total;
}

void Optimizer::runLocal(IrFunction& f, std::vector<std::string>& log)
{
if (m_level <= 0) return;
log.push_back("  " + f.name + "  (" + intToString(f.instCount()) + " instructions, -O" + intToString(m_level) + ")");
level1(f, log);
if (m_level >= 2) { int n = licm(f); if (n) log.push_back("    loop-invariant code motion: " + intToString(n)); }
}

void Optimizer::runInterprocedural(IrFunction& f, std::vector<std::string>& log)
{
if (m_level < 2) return;





int n = inlineCalls(f, 6, 16); if (n) log.push_back("    inlining (small functions): " + intToString(n));
level1(f, log);

if (n) { const int d = removeDeadRegions(f); if (d) log.push_back("    try regions nothing can throw into removed: " + intToString(d)); }

if (n) { int h = licm(f); if (h) { log.push_back("    loop-invariant code motion after inlining: " + intToString(h)); level1(f, log); } }
if (m_level >= 3) {
n = inlineCalls(f, 24, 24); if (n) log.push_back("    inlining (larger functions): " + intToString(n));
n = unrollLoops(f, 8, 40); if (n) log.push_back("    loop unrolling: " + intToString(n));
level1(f, log);
n = licm(f); if (n) log.push_back("    loop-invariant code motion: " + intToString(n));
level1(f, log);
}
}

void Optimizer::run(IrFunction& f, std::vector<std::string>& log, std::string* ssaForm)
{
if (m_level <= 0) return;
runLocal(f, log);
runInterprocedural(f, log);
runSsa(f, log, ssaForm);
}

namespace {







bool pinHandlerLocals(IrFunction& f)
{
f.computeCfg();
const size_t n = f.blocks.size();

std::vector<bool> normal(n, false), handler(n, false);
std::vector<int> work(1, 0);
if (n) normal[0] = true;
while (!work.empty()) {
int b = work.back(); work.pop_back();
const IrBlock& blk = f.blocks[static_cast<size_t>(b)];
for (size_t i = 0; i < blk.insts.size(); ++i) {
const IrInst& in = blk.insts[i];
if (in.op != IrInst::Br && in.op != IrInst::CondBr) continue;
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Block && in.args[a].id >= 0 && static_cast<size_t>(in.args[a].id) < n && !normal[static_cast<size_t>(in.args[a].id)]) {
normal[static_cast<size_t>(in.args[a].id)] = true; work.push_back(in.args[a].id);
}
}
}

for (size_t b = 0; b < n; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Block && in.args[a].id >= 0 && static_cast<size_t>(in.args[a].id) < n && !handler[static_cast<size_t>(in.args[a].id)]) {
handler[static_cast<size_t>(in.args[a].id)] = true; work.push_back(in.args[a].id);
}
}
while (!work.empty()) {
int b = work.back(); work.pop_back();
const std::vector<int>& s = f.blocks[static_cast<size_t>(b)].succs;
for (size_t k = 0; k < s.size(); ++k)
if (s[k] >= 0 && static_cast<size_t>(s[k]) < n && !handler[static_cast<size_t>(s[k])]) { handler[static_cast<size_t>(s[k])] = true; work.push_back(s[k]); }
}
for (size_t b = 0; b < n; ++b) if (handler[b] && normal[b]) return false;
for (size_t b = 0; b < n; ++b) {
if (!handler[b]) continue;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Local && in.args[a].id >= 0 && static_cast<size_t>(in.args[a].id) < f.locals.size())
f.locals[static_cast<size_t>(in.args[a].id)].addressTaken = true;
}
}
return true;
}


std::vector<bool> handlerBlocks(IrFunction& f)
{
f.computeCfg();
const size_t n = f.blocks.size();
std::vector<bool> handler(n, false);
std::vector<int> work;
for (size_t b = 0; b < n; ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
if (in.op != IrInst::TryBegin) continue;
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Block && in.args[a].id >= 0 && static_cast<size_t>(in.args[a].id) < n && !handler[static_cast<size_t>(in.args[a].id)]) {
handler[static_cast<size_t>(in.args[a].id)] = true; work.push_back(in.args[a].id);
}
}
while (!work.empty()) {
int b = work.back(); work.pop_back();
const std::vector<int>& s = f.blocks[static_cast<size_t>(b)].succs;
for (size_t k = 0; k < s.size(); ++k)
if (s[k] >= 0 && static_cast<size_t>(s[k]) < n && !handler[static_cast<size_t>(s[k])]) { handler[static_cast<size_t>(s[k])] = true; work.push_back(s[k]); }
}
return handler;
}




bool handlersSelfContained(IrFunction& f)
{
std::vector<bool> handler = handlerBlocks(f);

size_t firstTry = 0;
if (!f.blocks.empty()) {
const std::vector<IrInst>& e = f.blocks[0].insts;
while (firstTry < e.size() && e[firstTry].op != IrInst::TryBegin) ++firstTry;
}
std::set<int> allowed, forbidden;
for (size_t b = 0; b < f.blocks.size(); ++b)
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const int d = f.blocks[b].insts[i].dst;
if (d < 0) continue;
if (handler[b] || (b == 0 && i < firstTry)) allowed.insert(d); else forbidden.insert(d);
}
for (size_t b = 0; b < f.blocks.size(); ++b) {
if (!handler[b]) continue;
for (size_t i = 0; i < f.blocks[b].insts.size(); ++i) {
const IrInst& in = f.blocks[b].insts[i];
for (size_t a = 0; a < in.args.size(); ++a)
if (in.args[a].kind == IrOperand::Temp && (forbidden.count(in.args[a].id) || !allowed.count(in.args[a].id))) return false;
}
}
return true;
}

}

void Optimizer::runSsa(IrFunction& f, std::vector<std::string>& log, std::string* ssaForm)
{
if (m_level <= 0) return;
int before = f.instCount();

if (!f.hasTry || pinHandlerLocals(f)) {


const bool guarded = f.hasTry;
IrFunction saved;
if (guarded) saved = f;
SsaStats ss;
toSsa(f, ss);
log.push_back("    SSA construction: " + intToString(ss.promotedLocals) + " locals promoted, " + intToString(ss.phisInserted) + " phis");
for (int round = 0; round < 6; ++round) {
int c = 0, n;
n = constantFold(f); c += n; if (n) log.push_back("    [ssa] constant-fold: " + intToString(n));
n = copyPropagation(f); c += n; if (n) log.push_back("    [ssa] copy-propagation: " + intToString(n));
n = algebraic(f); c += n; if (n) log.push_back("    [ssa] algebraic simplification: " + intToString(n));
n = guarded ? 0 : gvn(f); c += n; if (n) log.push_back("    [ssa] global value numbering: " + intToString(n));
n = simplifyPhis(f); c += n; if (n) log.push_back("    [ssa] phi simplification: " + intToString(n));
n = deadCode(f); c += n; if (n) log.push_back("    [ssa] dead code elimination: " + intToString(n));
n = simplifyCfg(f); c += n; if (n) log.push_back("    [ssa] branch folding / block merging: " + intToString(n));
if (!c) break;
}
if (m_level >= 2) {


int h = licm(f);
if (h) {
log.push_back("    [ssa] loop-invariant code motion: " + intToString(h));
int n;
n = copyPropagation(f); if (n) log.push_back("    [ssa] copy-propagation: " + intToString(n));
n = deadCode(f); if (n) log.push_back("    [ssa] dead code elimination: " + intToString(n));
}
}
if (ssaForm) *ssaForm = printIr(f);
fromSsa(f, ss);
log.push_back("    SSA destruction: " + intToString(ss.phisRemoved) + " phis replaced by " + intToString(ss.copiesInserted) + " copies, " + intToString(ss.edgesSplit) + " critical edges split");
if (guarded && !handlersSelfContained(f)) {
f = saved;
log.push_back("    SSA undone: a handler would read a value computed after its setjmp");
}
} else {
log.push_back("    SSA skipped: a catch handler resumes the normal code");
}
level1(f, log);
verifyDebugTemps(f);
int after = f.instCount();
log.push_back("    result: " + intToString(before) + " -> " + intToString(after) + " instructions in the final phase, " + intToString(static_cast<int>(f.blocks.size())) + " blocks");
}

}
