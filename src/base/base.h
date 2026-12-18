#pragma once

#if _WIN64
	#define OS_WINDOWS 1
#elif __linux__
	#define OS_LINUX 1
#elif __APPLE__
	#define OS_MAC 1
#endif
#if _MSC_VER
	#define COMPILER_MSVC 1
#elif __clang__
	#define COMPILER_CLANG 1
#elif __GNUC__
	#define COMPILER_GCC 1
#endif
#if __x86_64__ || _M_X64
	#define ARCH_X64 1
#elif __aarch64__ || _M_ARM64
	#define ARCH_ARM64 1
#endif

#if OS_LINUX
	typedef __UINT8_TYPE__  u8;
	typedef __UINT16_TYPE__ u16;
	typedef __UINT32_TYPE__ u32;
	typedef __UINT64_TYPE__ u64;
	typedef __uint128_t u128;

	typedef __INT8_TYPE__  i8;
	typedef __INT16_TYPE__ i16;
	typedef __INT32_TYPE__ i32;
	typedef __INT64_TYPE__ i64;

	typedef _Float16 f16;
	typedef float    f32;
	typedef double   f64;

	typedef u8  b8;
	typedef i32 b32;

#else 
	#error OS not supported
#endif

#if COMPILER_CLANG
	#define no_debug __attribute__((nodebug))
	#define force_inline inline __attribute__((always_inline))
	#define no_asan  __attribute__((no_sanitize("address")))
	#define read_only __attribute__((section(".rodata")))
	#define Packed __attribute__((packed))
#else
	#error Compiler not supported.
#endif
	
#if BUILD_ASAN
	extern "C" void __asan_poison_memory_region(void const volatile* addr, u64 size);
	extern "C" void __asan_unpoison_memory_region(void const volatile* addr, u64 size);
	#define asan_poison_mem_region(addr, size)   __asan_poison_memory_region((addr), (size))
	#define asan_unpoison_mem_region(addr, size) __asan_unpoison_memory_region((addr), (size))
#else
	#define asan_poison_mem_region(addr, size)   ((void)(addr), (void)(size))
	#define asan_unpoison_mem_region(addr, size) ((void)(addr), (void)(size))
#endif

#define nil 0
#define var auto
#define unit_local 				static
#define unit_local_var static
#define local_persist  static
#define forward_var  		extern
#define global_var

#define U8_MAX  0xff
#define U16_MAX 0xffff
#define U32_MAX 0xffffffff
#define U64_MAX 0xffffffffffffffff
#define I8_MAX  0x7f
#define I16_MAX 0x7fff
#define I32_MAX 0x7fffffff
#define I64_MAX 0x7fffffffffffffff
#define I8_MIN  (-0x80)
#define I16_MIN (-0x8000)
#define I32_MIN (-0x80000000)
#define I64_MIN (-0x8000000000000000)
#define F32_MIN 1.17549435e-38f
#define F32_MAX 3.40282347e+38f
#define F64_MIN 2.2250738585072014e-308
#define F64_MAX 1.7976931348623157e+308
#define F32_SIGN     0x80000000
#define F32_EXPONENT 0x7F800000
#define F32_MANTISSA 0x7FFFFF
#define F32_EPSILONE 1.1920929e-7f
#define F32_INF      bit_cast(f32, 0x7F800000)
#define F32_NEG_INF  bit_cast(f32, 0xFF800000)
#define F64_SIGN     0x8000000000000000ull
#define F64_EXPONENT 0x7FF0000000000000ull
#define F64_MANTISSA 0x000FFFFFFFFFFFFFull
#define F64_EPSILONE 2.2204460492503131e-16
#define F64_INF      bit_cast(f64, 0x7FF0000000000000ull)
#define F64_NEG_INF  bit_cast(f64, 0xFFF0000000000000ull)
#define OS_PAGE_SIZE 4096

b32 is_inf(f32 x);
b32 is_nan(f32 x);
b32 is_finite(f32 x);
b32 is_inf(f64 x);
b32 is_nan(f64 x);
b32 is_finite(f64 x);
	
f32 copy_sign(f32 x, f32 s);
f64 copy_sign(f64 x, f64 s);

#define KB (1ull << 10)
#define MB (1ull << 20)
#define GB (1ull << 30)
#define TB (1ull << 40)
#define Thousand 1000ull
#define Million  1000000ull
#define Billion  1000000000ull

#define OffsetOf(T,m)        (u64)(&((T*)0)->m)
#define ContainerOf(ptr,T,m) (T*)(((u8*)(ptr) - OffsetOf(T,m)))

#define restrict       __restrict
#define unreachable    __builtin_unreachable()
#define bit_cast(T, x) __builtin_bit_cast(T, (x))

typedef __builtin_va_list VaList;
#define va_start(ap, param) __builtin_va_start(ap, param)
#define va_end(ap) 									__builtin_va_end(ap)
#define va_arg(ap, type) 			__builtin_va_arg(ap, type)
#define va_copy(dest, src)  __builtin_va_copy(dest, src)
#define alloca_with_align(size, align) (u8*)__builtin_alloca_with_align(size, (align)*8) // align in bits
#define alloca(size) (u8*)__builtin_alloca(size)

template<typename T> void swap(T& a, T& b) { T temp = a; a = b; b = temp; }

no_debug f32 KB_from_bytes(u64 x);
no_debug f32 MB_from_bytes(u64 x);
no_debug f32 GB_from_bytes(u64 x);

void mem_set(void *d, i32 byte, u64 size);
void mem_zero(void *d, u64 size);
void mem_copy(void* d, void* s, u64 size);
b32  mem_match(void* a, void* b, u64 size);
#define mem_zero_struct(x)       mem_zero((x), sizeof(*(x)))
#define mem_zero_array(x, c)     mem_zero((x), sizeof(*(x)) * (c))
#define mem_copy_struct(d, s)    mem_copy((d), (s), sizeof(*(d)))
#define mem_copy_array(d, s, c)  mem_copy((d), (s), sizeof(*(d)) * (c))
#define mem_match_struct(a, b)   mem_match((a), (b), sizeof(*(a)))
#define mem_match_array(a, b, c) mem_match((a), (b), sizeof(*(a)) * (c))

u64 align_up(u64 x, u64 a);
u64 align_down(u64 x, u64 a);
u64 align_pad_up(u64 x, u64 a);
u64 align_pad_down(u64 x, u64 a);
b32 is_aligned(u64 x, u64 a);
b32 is_pow2(u64 x);

struct Mat12 { f32 v[1][2]; };
struct Mat21 { f32 v[2][1]; };
struct Mat23 { f32 v[2][3]; };
struct Mat32 { f32 v[3][2]; };

#define bit_width(x) 				 (64 - __builtin_clzll(x))
u64 clz64(u64 v);
u32 clz32(u32 v);
u64 ctz64(u64 v);
u32 ctz32(u32 v);
u32 count_ones(u64 v);
u32 fls32(u32 size);
u64 fls64(u64 size);
u64 remove_lowest_bit(u64 v);
u32 remove_highest_bit32(u32 v);
u64 remove_highest_bit64(u64 v);
b32 has_bit(u64 x, u64 pos);
b32 has_flag(u64 x, u64 f);
#define set_flag(var, set, mask) ((set) ? (var) |= (mask) : (var) &= ~(mask))

#define Max(a, b)              ((a) > (b) ? (a) : (b))
#define Min(a, b)              ((a) < (b) ? (a) : (b))
#define Max3(a, b, c)          Max(Max((a),(b)), (c))
#define Min3(a, b, c)          Min(Min((a),(b)), (c))
#define ClampTop(x, a)         Min((x), (a))
#define ClampBot(x, a)         Max((x), (a))
#define Clamp(x, a, b)         ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))
#define Clamp01(x)             Clamp((x), 0, 1)
#define Clamp11(x)             Clamp((x), -1, 1)
#define ReverseClamp(x, a, b)  ((x) < (a) ? (b) : (b) < (x) ? (a) : (x))
#define Square(x)              ((x) * (x))
#define Cube(x)                ((x) * (x) * (x))
#define Sign(x)                (((x) < 0) ? -1 : 1)
#define Abs(x)                 (((x) < 0) ? -(x) : (x))
#define InRange(a, x, b)							((a) <= (x) && (x) < (b))
#define IsBetween(a, x, b)					((a) <= (x) && (x) <= (b))

u64 mod_pow2(u64 x, u64 b);
u64 div_pow2(u64 x, u64 b);
u64 div_ceil(u64 x, u64 b);
u64 round_up(u64 x, u64 a);
u64 round_down(u64 x, u64 a);
u64 compose_u64(u32 a, u32 b);
u32 next_pow2(u32 x);
u32 prev_pow2(u32 x);

#define ArrayCount(x)   (sizeof((x)) / sizeof((x)[0]))
#define ArrayZero(arr)  mem_zero((arr), sizeof((arr)))
#define ArrayCopy(d, s) mem_copy((d), (s), sizeof((d)))
#define Assign(a,b)    (*((u8**)(&(a))) = (u8*)(b))
#define _Stringify(S)  #S
#define Stringify(S)   _Stringify(S)
#define _Glue(A,B)     A##B
#define Glue(A,B)      _Glue(A,B)
#define Def(val, def)    								((val) ? (val) : (def))
#define DefSet(val, def) 								((!val) ? (val) = (def) : (val))
#define DefIf(val, expr, def) 			((val) == (expr) ? (def) : (val))
#define DefIfSet(val, expr, def) ((val) == (expr) ? (val) = (def) : (val))
#define MakeId(T) struct T {u32 idx : 24, gen : 8;}
#define For 																						for(;;)
#define Loop(it, c)          					for(i32 it = 0; it < c; it++)
#define LoopReverse(it, c)    				for(i32 it = (c) - 1; it >= 0; --it)
#define LoopOff(it, li, hi)       for(i32 it = (li); it < (hi); it++)
#define LoopEnum(it, type)        for(type it = (type)0; it < type##_COUNT; it = (type)(it+1))
#define LoopEnumNonZero(it, type) for(type it = (type)1; it < type##_COUNT; it = (type)(it+1))
#define LoopRange(it, range)      for(i32 it = (range).min; it < (range).max; it++)
#define LoopNode(it, first)       for(var* it = first; it != 0; it = it->next)
#define LoopNodeReverse(it, last) for(var* it = last; it != 0; it = it->prev)
// #define LoopINode(it, first, arr) for(var it = first; it != 0; it = (arr)[it].next)
// #define LoopINodeEx(it, first, arr, suffix)	for(var it = first; (it)suffix != 0; it = (arr)[(it)suffix].next)

// #define X(a, ...) X_IMPL(a, ##__VA_ARGS__, 3)
// #define X_IMPL(a, value, ...) x_foo(a, value)

// #define X_1(a) x_foo(a, 3)
// #define X_2(a, value) x_foo(a, value)
// #define X_SELECT(_1, _2, NAME, ...) NAME
// #define X(...) X_SELECT(__VA_ARGS__, X_2, X_1)(__VA_ARGS__)

#define Trap() __builtin_trap()
#define DebugTrap() __builtin_debugtrap()
#define InvalidDefaultCase  default: {InvalidPath;}
#define NotImplemented      DebugTrap()
#define AssertAlways(x)     (x) ? NoOp(0) : Trap()
#define NoOp(x) (void)(x)
#if BUILD_DEBUG
	#define InvalidPath DebugTrap()
	#define Assert(x) (x) ? NoOp(0) : DebugTrap()
	#define AssertMsg(x, message, ...) (x) ? NoOp(0) : (log_error(message, ##__VA_ARGS__), DebugTrap())
	#define AssertOk(x) Assert(x)
#else
	#define InvalidPath unreachable
	#define Assert(x)
	#define AssertMsg(x, message, ...)
	#define AssertOk(x) x
#endif

////////////////////////////////////////////////////////////////////////
// Atomic Operations
#define ATOMIC_SEQ_CST 	__ATOMIC_SEQ_CST
#define ATOMIC_RELAXED __ATOMIC_RELAXED
#define ATOMIC_ACQUIRE __ATOMIC_ACQUIRE
#define ATOMIC_RELEASE __ATOMIC_RELEASE
#define atomic_inc_explicit(x, order)       __atomic_fetch_add((x), 1, (order))
#define atomic_dec_explicit(x, order)       __atomic_fetch_sub((x), 1, (order))
#define atomic_add_explicit(x, v, order)    __atomic_fetch_add((x), (v), (order))
#define atomic_sub_explicit(x, v, order)    __atomic_fetch_sub((x), (v), (order))
#define atomic_load_explicit(x, order)      __atomic_load_n((x), (order))
#define atomic_store_explicit(x, v, order)  __atomic_store_n((x), (v), (order))
#define atomic_or_explicit(x, v, order)     __atomic_fetch_or((x), (v), (order))
#define atomic_and_explicit(x, v, order)    __atomic_fetch_and((x), (v), (order))
#define atomic_nand_explicit(x, v, order)   __atomic_fetch_nand((x), (v), (order))
#define atomic_xor_explicit(x, v, order)    __atomic_fetch_xor((x), (v), (order))
#define atomic_swap_explicit(x, v, order)   __atomic_exchange_n((x), (v), (order))
#define atomic_cmp_swap_explicit(x, expect, v, success_order, failure_order) __atomic_compare_exchange_n((x), (expect), (v), 0, (success_order), (failure_order))
#define atomic_cmp_swap_weak_explicit(x, expect, v, success_order, failure_order) __atomic_compare_exchange_n((x), (expect), (v), 1, (success_order), (failure_order))
#define atomic_inc(x)      atomic_inc_explicit((x), ATOMIC_SEQ_CST)
#define atomic_dec(x)      atomic_dec_explicit((x), ATOMIC_SEQ_CST)
#define atomic_add(x, v)   atomic_add_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_sub(x, v)   atomic_sub_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_load(x)     atomic_load_explicit((x), ATOMIC_SEQ_CST)
#define atomic_store(x, v) atomic_store_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_or(x, v)    atomic_or_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_and(x, v)   atomic_and_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_nand(x, v)  atomic_nand_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_xor(x, v)   atomic_xor_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_swap(x, v)  atomic_swap_explicit((x), (v), ATOMIC_SEQ_CST)
#define atomic_cmp_swap(x, expect, v) atomic_cmp_swap_explicit((x), (expect), (v), (ATOMIC_SEQ_CST), (ATOMIC_SEQ_CST))
#define atomic_cmp_swap_weak(x, expect, v) atomic_cmp_swap_weak_explicit((x), (expect), (v), (ATOMIC_SEQ_CST), (ATOMIC_SEQ_CST))
#define atomic_cmp_set(x, expect, v) 					({typeof(*(x)) temp = expect; atomic_cmp_swap(x, &temp, v);})
#define atomic_cmp_swap_old(x, expect, v) ({typeof(*(x)) temp = expect; atomic_cmp_swap(x, &temp, v); temp;})

////////////////////////////////////////////////////////////////////////
// Defer
struct _DeferDummy {};
template <typename F> struct _Defer { F f; ~_Defer() { f(); } };
template <typename F> _Defer<F> operator+(_DeferDummy, F f) { return {f}; }
#define defer auto Glue(_defer_, __LINE__) = _DeferDummy{} + [&]()
#define DeferLoop(begin, end) for(int _i_ = ((begin), 1); _i_; _i_ = 0, (end))
#define DeferLoopIf(begin, end) for(int _i_ = (begin); _i_; _i_ = false, (end))

////////////////////////////////////////////////////////////////////////
// Circular Linked List
#define cdll_list_init_ex(a, n, next, prev) \
	(a[n].next = n,                        \
		a[n].prev = n)
#define cdll_insert_before_ex(a, at, n, next, prev) \
	a[n].next = at;                            \
	a[n].prev = a[at].prev;                    \
	a[a[at].prev].next = n;                    \
	a[at].prev = n;
#define cdll_insert_after_ex(a, at, n, next, prev) \
	a[n].next = a[at].next;                      \
	a[n].prev = at;                              \
	a[a[at].next].prev = n;                      \
	a[at].next = n;
#define cdll_remove_ex(a, n, next, prev) \
	a[a[n].next].prev = a[n].prev;           \
	a[a[n].prev].next = a[n].next;
#define cdll_init(a, x) 													cdll_list_init_ex(a, x, next, prev)
#define cdll_insert_before(a, at, n) cdll_insert_before_ex(a, at, n, next, prev)
#define cdll_insert_after(a, at, n) 	cdll_insert_after_ex(a, at, n, next, prev)
#define cdll_remove(a, n) 											cdll_remove_ex(a, n, next, prev)

#define pcdll_init_ex(at, next, prev) \
	(at)->next = at;                   \
	(at)->prev = at;
#define pcdll_insert_before_ex(at, n, next, prev) \
	(n)->next = (at);                        \
	(n)->prev = (at)->prev;                  \
	(at)->prev->next = n;                    \
	(at)->prev = n;
#define pcdll_insert_after_ex(at, n, next, prev) \
	(n)->next = (at)->next;                    \
	(n)->prev = at;                            \
	(at)->next->prev = n;                      \
	(at)->next = n;
#define pcdll_remove_ex(n, next, prev) \
	(n)->next->prev = (n)->prev;           \
	(n)->prev->next = (n)->next;
#define pcdll_init(at) pcdll_init_ex(at, next, prev)
#define pcdll_insert_before(at, n) pcdll_insert_before_ex(at, n, next, prev)
#define pcdll_insert_after(at, n) pcdll_insert_after_ex(at, n, next, prev)
#define pcdll_remove(n)	pcdll_remove_ex(n, next, prev)

////////////////////////////////////////////////////////////////////////
// Doulby Linked List
#define dll_push_back_ex(arr, first, last, n, next, prev)  \
	((arr)[n].prev = (last),                                \
		(arr)[n].next = 0,                                     \
		((last) ? ((arr)[last].next = (n)) : ((first) = (n))), \
		(last) = (n))
#define dll_remove_ex(arr, first, last, n, next, prev)           \
	(((arr)[n].prev ? ((arr)[(arr)[n].prev].next = (arr)[n].next) \
																	: ((first) = (arr)[n].next)),                 \
		((arr)[n].next ? ((arr)[(arr)[n].next].prev = (arr)[n].prev) \
																	: ((last) = (arr)[n].prev)))
#define dll_push_back(arr, first, last, n)  dll_push_back_ex(arr, first, last, n, next, prev)
#define dll_remove(arr, first, last, n)     dll_remove_ex(arr, first, last, n, next, prev)

#define pdll_list_push_back_ex(first, last, n, next, prev)    \
	((n)->prev = (last),                                \
	 (n)->next = nil,                                  \
	 ((last) ? ((last)->next = (n)) : ((first) = (n))), \
	 (last) = (n))
#define pdll_list_remove_ex(first, last, n, next, prev) \
	(((n)->prev ? ((n)->prev->next = (n)->next)   \
													: ((first) = (n)->next)),         \
		((n)->next ? ((n)->next->prev = (n)->prev)   \
													: ((last) = (n)->prev)))
#define pdll_list_push_back(first, last, n)  pdll_list_push_back_ex(first, last, n, next, prev)
#define pdll_list_remove(first, last, n)     pdll_list_remove_ex(first, last, n, next, prev)

////////////////////////////////////////////////////////////////////////
// Singly Linked List
#define psll_stack_push_ex(first, n, next) \
	((n)->next = (first), (first) = (n))
#define psll_stack_pop_ex(first, next) \
	((first) = (first)->next)
#define psll_stack_push(first, n)       psll_stack_push_ex(first, n, next)
#define psll_stack_pop(first)           psll_stack_pop_ex(first, next)

#define psll_queue_push_ex(first, last, n, next)         \
	((n)->next = nil,                                  \
		((last) ? ((last)->next = (n)) : ((first) = (n))), \
		(last) = (n))
#define psll_queue_pop_ex(first, last, next)          \
	(((first) == (last)) ? ((first) = (last) = nil) \
																						: ((first) = (first)->next))
#define psll_queue_push(first, last, n) psll_queue_push_ex(first, last, n, next)
#define psll_queue_pop(first, lsat, n)  psll_queue_pop_ex(first, last, next)

#define cpu_pause() __builtin_ia32_pause()
#define cpu_now() __rdtsc()
void cpu_find_frequency();
f64 ms_from_tsc(u64 tsc);

typedef u32 Futex;
struct Mutex { Futex futex; };
struct CondVar { Futex futex; };
struct Semaphore { Futex futex; };
struct OS_Handle { u64 v; };

struct String {
	u8* str;
	u64 size;
	String() = default;
	no_debug String(const char* str_);
	no_debug String(u8* str, u64 size):str(str),size(size){}
};

struct HotReloadData {
	void* ctx;
	String lib_path;
};

b32  bitset_get(u64* b, u64 i)    { return (b[i >> 6] >> (i & 63)) & 1; }
void bitset_set(u64* b, u64 i)    { b[i >> 6] |=  u64(1) << (i & 63); }
void bitset_clear(u64* b, u64 i)  { b[i >> 6] &= ~(u64(1) << (i & 63)); }
void bitset_toggle(u64* b, u64 i) { b[i >> 6] ^=  u64(1) << (i & 63); }
void bitset_assign(u64* b, u64 i, b32 v) {
	u64 m = u64(1) << (i & 63);
	u64& w = b[i >> 6];
	w = (w & ~m) | (u64(v != 0) * m);
}

struct RingBuffer {
	u8* base;
	u64 size;
	u64 write;
	u64 read;
};
RingBuffer ring_make(void* base, u64 size);
u64 ring_used(RingBuffer& r);
u64 ring_free(RingBuffer& r);
b32 ring_empty(RingBuffer& r);
void ring_reset(RingBuffer& r);
void ring__plan_nowrap(RingBuffer& r, u64 pos, u64 bytes, u64 align, u64* out_offset, u64* out_advance);
void ring__copy_in(RingBuffer& r, u64 offset, void* src, u64 bytes);
void ring__copy_out(RingBuffer& r, u64 offset, void* dst, u64 bytes);
b32 ring_try_alloc(RingBuffer& r, u64 bytes, u64* out_offset, u64 align = 1);
u64 ring_alloc(RingBuffer& r, u64 bytes, u64 align = 1);
void ring_release_to(RingBuffer& r, u64 pos);
void ring_release(RingBuffer& r, u64 bytes);
b32 ring_try_write(RingBuffer& r, void* src, u64 bytes, u64* out_offset = 0);
b32 ring_try_write_nowrap(RingBuffer& r, void* src, u64 bytes, u64* out_offset = 0);
u64 ring_write(RingBuffer& r, void* src, u64 bytes);
u64 ring_write_nowrap(RingBuffer& r, void* src, u64 bytes);
b32 ring_try_peek(RingBuffer& r, void* dst, u64 bytes);
b32 ring_try_read(RingBuffer& r, void* dst, u64 bytes, u64* out_offset = 0);
b32 ring_try_read_nowrap(RingBuffer& r, void* dst, u64 bytes, u64* out_offset = 0);
u64 ring_read(RingBuffer& r, void* dst, u64 bytes);
u64 ring_read_nowrap(RingBuffer& r, void* dst, u64 bytes);

template<typename T> struct Slice {
	T* data;
	u64 count;
	no_debug T& operator[](u64 idx) {
		Assert(idx < count);
		return data[idx];
	}
	T* begin() { return data; }
	T* end() { return data + count; }
};
typedef Slice<u8> Bytes;
template<typename T, no_debug u64 N> Slice<T> slice(T (&a)[N]) { return {a, N}; }

template<typename T> no_debug Slice<T> slice(Slice<T> a, u64 li, u64 hi)        { Assert(li <= hi && hi <= a.count); return {a.data + li, hi - li}; }
template<typename T> no_debug Slice<T> slice_off(Slice<T> a, u64 off, u64 size) { Assert(off+size <= a.count); return {a.data + off, size}; }
template<typename T> no_debug Slice<T> slice_prefix(Slice<T> a, u64 n)          { Assert(n <= a.count); return {a.data, n}; }
template<typename T> no_debug Slice<T> slice_postfix(Slice<T> a, u64 n)         { Assert(n <= a.count); return {a.data + (a.count - n), n}; }
template<typename T> no_debug Slice<T> slice_skip(Slice<T> a, u64 n)            { Assert(n <= a.count); return {a.data + n, a.count - n}; }
template<typename T> no_debug Slice<T> slice_chop(Slice<T> a, u64 n)            { Assert(n <= a.count); return {a.data, a.count - n}; }

template<typename T> no_debug u64 slice_bytes(Slice<T> s)  { return s.count * sizeof(T); }
template<typename T> no_debug Bytes bytes_from(Slice<T> s) { return {(u8*)s.data, s.count * sizeof(T)}; }
template<typename T> no_debug Bytes bytes_from(T* s)       { return {(u8*)s, sizeof(T)}; }

template<typename To, typename From> no_debug Slice<To> slice_cast(Slice<From> s) {
	Assert((s.count * sizeof(From)) % sizeof(To) == 0);
	Assert(is_aligned(u64(s.data), alignof(To)));
	return {(To*)s.data, slice_bytes(s) / sizeof(To)};
}
template<typename T> no_debug void slice_copy(Slice<T> dst, Slice<T> src) { Assert(dst.count >= src.count); mem_copy_array(dst.data, src.data, src.count); }
template<typename T> void slice_reverse(Slice<T> s) { Loop(i, s.count/2) swap(s[i], s[s.count - 1 - i]); }
void mem_copy(void* d, Bytes s);

////////////////////////////////////////////////////////////////////////
// RandyGaul stackless coroutine
#define COROUTINE_MAX_DEPTH 8
#define COROUTINE_CASE_OFFSET Million
#define COROUTINE_STACK_SIZE 512
struct Coroutine {
	f32 wait_elapsed;
	f32 for_elapsed;
	u32 flag;
	u32 index;
	u32 line[COROUTINE_MAX_DEPTH];
	u32 stack_pointer;
	u8 stack[COROUTINE_STACK_SIZE];
};
u8* restrict _coroutine_var(Coroutine& co, u32 size);
#define co_var(co, T) *(T*)_coroutine_var(co, sizeof(T))

#define co_begin(co)              \
	do {                             \
		var& __co = co;															  \
		__co.flag = 0;                  \
		switch(__co.line[__co.index]) { \
			default:

#define co_case(name)     \
	case __LINE__:           \
	name: __co.line[__co.index] = __LINE__;

#define co_wait(time)                \
	do {                                \
		case __LINE__:                     \
			__co.line[__co.index] = __LINE__; \
			__co.wait_elapsed += dt;          \
			if(__co.wait_elapsed < time) {    \
				co_exit();																							\
			} else __co.wait_elapsed = 0;     \
	} while(0)

#define co_for_begin(time)                 \
	do {                                \
		case __LINE__:                     \
			__co.line[__co.index] = __LINE__; \
			__co.for_elapsed += dt;           \
			if(__co.for_elapsed >= (time)) {  \
				__co.for_elapsed = 0;            \
				break;                           \
			}
#define co_for_end() \
		co_exit(); \
	} while (0)

#define co_exit()   \
	do {               \
		__co.flag = 1;    \
		goto __co_end;    \
	} while(0)

#define co_yield()                  \
	do {                               \
		__co.line[__co.index] = __LINE__; \
		co_exit();                        \
		case __LINE__:;                   \
	} while(0)

#define co_call(...)                                                                            \
	__co.flag = 0;                                                                                 \
	case __LINE__:                                                                                 \
		Assert(__co.index < COROUTINE_MAX_DEPTH);                                                       \
		__co.line[__co.index++] = __LINE__;                                                           \
		__VA_ARGS__;                                                                                  \
		__co.index--;                                                                                 \
		if(__co.flag) {                                                                               \
			goto __co_end;                                                                               \
		} else {                                                                                      \
			case __LINE__ + COROUTINE_CASE_OFFSET: __co.line[__co.index] = __LINE__ + COROUTINE_CASE_OFFSET; \
		}

#define co_end()          																	  \
	}                        																	  \
	__co.line[__co.index] = 0; 																	\
	__co_end:;               																	  \
	if(__co.index == 0) __co.stack_pointer = 0; \
	} while(0)

////////////////////////////////////////////////////////////////////////
// Simd
// #include <smmintrin.h>

typedef float __v4sf __attribute__((__vector_size__(16)));
typedef unsigned int __v4su __attribute__((__vector_size__(16)));
typedef f32 __m128 __attribute__((__vector_size__(16), __aligned__(16)));
typedef f32 __m128_u __attribute__((__vector_size__(16), __aligned__(1)));
typedef int __v4si __attribute__((__vector_size__(16)));
typedef long long __m128i __attribute__((__vector_size__(16), __aligned__(16)));

union f32x4 {
	__m128 p;
	f32 v[4];
};

#define SimdShuffle(a, b, c, d) (((d) << 6) | ((c) << 4) | ((b) << 2) | (a))
#define simd_shuffle(a, b, imm) f32x4(_mm_shuffle_ps(a.p, b.p, imm))

f32x4 simd_load(void* p);
void simd_store(f32x4 x, void* p);
f32x4 simd_splat(f32 x);
f32x4 simd_make(f32 x, f32 y, f32 z, f32 w);
f32x4 simd_zero();

f32x4 operator+(f32x4 a, f32x4 b);
f32x4 operator-(f32x4 a, f32x4 b);
f32x4 operator-(f32x4 a);
f32x4 operator*(f32x4 a, f32x4 b);
f32x4 operator/(f32x4 a, f32x4 b);
f32x4 operator^(f32x4 a, f32x4 b);
f32x4 operator&(f32x4 a, f32x4 b);
f32x4 operator|(f32x4 a, f32x4 b);

f32x4 operator<(f32x4 a, f32x4 b);
f32x4 operator<=(f32x4 a, f32x4 b);
f32x4 operator>(f32x4 a, f32x4 b);
f32x4 operator>=(f32x4 a, f32x4 b);
f32x4 operator==(f32x4 a, f32x4 b);
f32x4 operator!=(f32x4 a, f32x4 b);

f32x4& operator+=(f32x4& a, f32x4 b);
f32x4& operator-=(f32x4& a, f32x4 b);
f32x4& operator*=(f32x4& a, f32x4 b);
f32x4& operator/=(f32x4& a, f32x4 b);
f32x4& operator^=(f32x4& a, f32x4 b);
f32x4& operator&=(f32x4& a, f32x4 b);
f32x4& operator|=(f32x4& a, f32x4 b);

f32x4 simd_min(f32x4 a, f32x4 b);
f32x4 simd_max(f32x4 a, f32x4 b);
f32x4 simd_andnot(f32x4 a, f32x4 b);
f32x4 simd_sqrt(f32x4 a);
f32x4 simd_blend(f32x4 a, f32x4 m, f32x4 b);
f32x4 simd_floor(f32x4 a);
u32 simd_movemask(f32x4 a);
f32x4 simd_unpacklo(f32x4 a, f32x4 b);
f32x4 simd_unpackhi(f32x4 a, f32x4 b);
f32x4 simd_movelh(f32x4 a, f32x4 b);
f32x4 simd_movehl(f32x4 a, f32x4 b);
f32x4 simd_abs(f32x4 a);
f32x4 simd_sign_bit(f32x4 a);
f32x4 simd_sign_of(f32x4 a);
f32x4 simd_clamp(f32x4 a, f32x4 x, f32x4 b);
f32x4 simd_clamp01(f32x4 x);

enum LogLevel {
	LogLevel_Trace = 1,
	LogLevel_Debug,
	LogLevel_Info,
	LogLevel_Warn,
	LogLevel_Error,
};
void _log_msg(LogLevel level, String fmt, ...);
void printv(String fmt, VaList args, b32 newline);
void print(String fmt, ...);
void println(String fmt, ...);

#define BUILD_LOG 1
#if BUILD_LOG
	#define log_trace(message, ...) _log_msg(LogLevel_Trace, message, ##__VA_ARGS__)
	#define log_debug(message, ...) _log_msg(LogLevel_Debug, message, ##__VA_ARGS__)
	#define log_info(message, ...) _log_msg(LogLevel_Info, message, ##__VA_ARGS__)
	#define log_warn(message, ...) _log_msg(LogLevel_Warn, message, ##__VA_ARGS__)
	#define log_error(message, ...) _log_msg(LogLevel_Error, message, ##__VA_ARGS__)
#else
	#define log_trace(message, ...)
	#define log_debug(message, ...)
	#define log_info(message, ...)
	#define log_warn(message, ...)
	#define log_error(message, ...)
#endif

////////////////////////////////////////////////////////////////////////
// @Math
#define PI 											3.14159265358f
#define TAU           (PI * 2)
#define EULER    	    2.71828182846f
#define FLOAT_EPSILON 1e-5f

union V2u8  {struct{u8 x,y;}; u8 v[2];};
union V2i8  {struct{i8 x,y;}; i8 v[2];};
union V2i16 {struct{i16 x,y;}; i16 v[2];};
union V2u16 {struct{u16 x,y;}; u16 v[2];};
union V2u   {struct{u32 x,y;}; u32 v[2];};
union V2i   {struct{i32 x,y;}; i32 v[2];};
union V2f16 {struct{f16 x,y;}; f16 v[2];};
union V2    {struct{f32 x,y;}; f32 v[2];};
typedef V2i V2b;

union V3u8  {struct{u8 x,y,z;}; u8 v[3];};
union V3i8  {struct{i8 x,y,z;}; i8 v[3];};
union V3u16 {struct{u16 x,y,z;}; u16 v[3];};
union V3i16 {struct{i16 x,y,z;}; i16 v[3];};
union V3u   {struct{u32 x,y,z;}; u32 v[3];};
union V3i   {struct{i32 x,y,z;}; i32 v[3];};
union V3f16 {struct{f16 x,y,z;}; f16 v[3];};
union V3    {struct{f32 x,y,z;}; struct{V2 xy;}; f32 v[3];};
typedef V3i V3b;

union V4   {struct{f32 x,y,z,w;}; V3 xyz; f32 v[4];};
union V4u8 {struct{u8 x,y,z,w;}; u8 v[4];};
union V4u  {struct{u32 x,y,z,w;}; u32 v[4];};
struct M2x2 {f32 v[2][2];};
struct M3x2 {f32 v[3][2];};
struct M3x3 {f32 v[3][3];};
struct M4x3 {f32 v[4][3];};
struct M4x4 {f32 v[4][4];};

struct Rng1u   {u32 min,max;};
struct Rng1i   {i32 min,max;};
struct Rng1u64 {u64 min,max;};
struct Rng1    {f32 min,max; };
union Rng2     {struct{V2 min,max;}; struct {f32 x0,y0,x1,y1;};};
union Rng2u    {struct{V2u min,max;}; struct{u32 x0,y0,x1,y1;};};
union Rng3     {struct{V3 min,max;}; struct {f32 x0,y0,z0,x1,y1,z1;};};

struct Transform { V3 pos; V4 rot; V3 scale; };
struct Ray 						{ V3 pos; V3 dir; };
struct Polar2 			{ f32 r; f32 theta; };
struct Plane 				{ V3 norm; f32 dist; };
struct Frustum 		{ V4 planes[6]; };
struct Orbit2 { V2 center; f32 radius, angle; };
struct Orbit3 { V3 center; V3 u, v; f32 radius, angle; };

V2 v2(f32 x);
V2 v2(V2u v);

V2f16 v2f16(V2 v);

V2i v2i(V2 v);

V3 v3(f32 x);
V3 v3(V3f16 v);

V3f16 v3f16(V3 v);

V4 v4(f32 x);
V4 v4(V3 xyz, f32 w);

#define DEG2RAD (PI / 180.0f)
#define RAD2DEG (180.0f / PI)

#define V2_UP    V2{0,1}
#define V2_DOWN  V2{0,-1}
#define V2_LEFT  V2{-1,0}
#define V2_RIGHT V2{1,0}
#define V3_UP 				 V3{0,1,0}
#define v3_down 		 V3{0,-1,0}
#define V3_LEFT 		 V3{-1,0,0}
#define V3_RIGHT   V3{1,0,0}
#define V3_FORWARD V3{0,0,1}
#define V3_BACK    V3{0,0,-1}
#define QUAT_IDENTITY V4{0, 0, 0, 1}
#define M4X4_IDENTITY M4x4{ \
	1,0,0,0, \
	0,1,0,0, \
	0,0,1,0, \
	0,0,0,1  \
}

////////////////////////////////////////////////////////////////////////
// Float Ops
no_debug f32 Sin(f32 x);
no_debug f32 Cos(f32 x);
no_debug f32 Tan(f32 x);
no_debug f32 Asin(f32 x);
no_debug f32 Acos(f32 x);
no_debug f32 Atan2(f32 y, f32 x);
no_debug f32 Sqrt(f32 x);
no_debug f32 Pow(f32 a, f32 b);
no_debug f32 Floor(f32 x);
no_debug f32 Ceil(f32 x);
no_debug f32 Round(f32 x);
no_debug f32 Mod(f32 a, f32 b);
no_debug f32 Trunc(f32 x);
no_debug f32 Exp(f32 x);
no_debug f32 Loge(f32 x);
no_debug f32 Log2(f32 x);
no_debug f32 Log10(f32 x);
no_debug void Sincos(f32 rad, f32* a, f32* b);

f32 round_from_zero(f32 x);
f32 ceil_to(f32 x, f32 step);
f32 floor_to(f32 x, f32 step);
f32 round_to(f32 x, f32 step);
f32 round_floor(f32 x);
f32 round_floor_to(f32 x, f32 step);

f64 mod_trunc(f64 x, f64 m);
no_debug f32 fract(f32 x);
f32 fract_to(f32 x, f32 step);

u8    pack_unorm8(f32 v);
i8    pack_snorm8(f32 v);
u16   pack_unorm16(f32 v);
i16   pack_snorm16(f32 v);
V2u8  pack_v2_unorm8(V2 v);
V2i8  pack_v2_snorm8(V2 v);
V2u16 pack_v2_unorm16(V2 v);
V2i16 pack_v2_snorm16(V2 v);
V3u8  pack_v3_unorm8(V3 v);
V3i8  pack_v3_snorm8(V3 v);
V3u16 pack_v3_unorm16(V3 v);
V3i16 pack_v3_snorm16(V3 v);

V4 rgba_from_u32(u32 hex);
V3 rgb_from_u32(u32 hex);
u32 u32_from_rgba(V4 rgba);
u32 u32_from_rgb(V3 rgb);
u32 u32_from_rgba(u32 r, u32 g, u32 b, u32 a);
u32 u32_from_rgb(u32 r, u32 g, u32 b);
V3 rgb_from_hsv(V3 hsv);
V3 hsv_from_rgb(V3 rgb);
V4 rgba_from_hsva(V4 hsva);
V4 hsva_from_rgba(V4 rgba);

u8 rotate_left8(u8 x, i32 k);
u16 rotate_left16(u16 x, i32 k);
u32 rotate_left32(u32 x, i32 k);
u64 rotate_left64(u64 x, i32 k);

////////////////////////////////////////////////////////////////////////
// Hash
#define HASH_DEFAULT_SEED 0x9e3779b97f4a7c15ull
u64 hash_bytes(Bytes data, u64 seed = HASH_DEFAULT_SEED);
u64 hash(u64 x);
u64 hash(u64 a, u64 b);
u64 hash(u64 a, u64 b, u64 c);
u64 hash(u64 a, u64 b, u64 c, u64 d);
u64 hash(String x, u64 seed = HASH_DEFAULT_SEED);

////////////////////////////////////////////////////////////////////////
// Random
no_debug u64 rand_u64();
no_debug u32 rand_u32();
no_debug u32 rand_u32_max(u32 max);
no_debug u32 rand_u32_rng(u32 min, u32 max);
no_debug i32 rand_i32();
no_debug i32 rand_i32_max(i32 max);
no_debug i32 rand_i32_rng(i32 min, i32 max);
no_debug f32 rand_f32();
no_debug f32 rand_f32_11();
no_debug f32 rand_f32_max(f32 max);
no_debug f32 rand_f32_rng(f32 min, f32 max);
no_debug f32 rand_f32_around(f32 base, f32 radius);
no_debug f32 rand_f32_signed(f32 magnitude);
no_debug b32 rand_b32();
void rand_seed(u64 seed);
template<typename T> void rand_shuffle(Slice<T> data) {
	Loop(i, data.count) {
		u32 j = rand_u32_max(data.count);
		swap(data[i], data[j]);
	}
}
template<typename T> T rand_choice(Slice<T> s) { return s[rand_u32()%s.count]; }
V2 rand_in_disk();
V3 rand_in_sphere();

u64 rand_u64(u64 gen);
f32 rand_f32(u64 gen);
f32 rand_f32_rng(u64 gen, f32 min, f32 max);

V2 v2_rand(V2 a, V2 b);
V2 v2_rand();
V2 v2_rand_11();
V3 v3_rand(V3 a, V3 b);
V3 v3_rand();
V3 v3_rand_11();

////////////////////////////////////////////////////////////////////////
// Misc
f32 safe_divn(f32 a, f32 b, f32 n);
f32 safe_div0(f32 a, f32 b);
f32 safe_div1(f32 a, f32 b);
i32 wrap_i32(i32 x, i32 min, i32 max);
f32 wrap_f32(f32 x, f32 min, f32 max);
f32 lerp(f32 a, f32 b, f32 t);
f64 lerp_f64(f64 a, f64 b, f64 t);
f32 lerp_clamp(f32 a, f32 b, f32 t);
f32 unlerp(f32 a, f32 b, f32 x);
f64 unlerp_f64(f64 a, f64 b, f64 x);
f32 remap(f32 x, f32 old_min, f32 old_max, f32 new_min, f32 new_max);
f32 remap(f32 x, f32 old_max, f32 new_max);
f64 remap_f64(f64 x, f64 old_min, f64 old_max, f64 new_min, f64 new_max);
f64 remap_f64(f64 x, f64 old_max, f64 new_max);
f32 remap_clamp(f32 x, f32 old_min, f32 old_max, f32 new_min, f32 new_max);
f32 approach(f32 from, f32 to, f32 step);

f32 exp_decay(f32 x, f32 target, f32 decay, f32 dt);

f32 wrap_2pi(f32 a);
f32 wrap_pi(f32 a);
f32 angle_delta(f32 from, f32 to);
f32 angle_delta_cw(f32 from, f32 to);
f32 angle_delta_ccw(f32 from, f32 to);
f32 angle_delta_longest(f32 from, f32 to);
f32 angle_approach(f32 from, f32 to, f32 step);

Polar2 cartesian_to_polar(V2 p);
V2 polar_to_cartesian(Polar2 p);

V2 orbit_pos(Orbit2 o);
V3 orbit_pos(Orbit3 o);

V3 spherical_coord(f32 r, f32 theta, f32 phi);
V3 cylindrical_coord(f32 r, f32 theta, f32 z);

void plane_basis(V3 n, V3* u, V3* v);
V3 best_fit_norm(Slice<V3> v);
f32 plane_signed_dist(V3 p, V3 n, f32 d);
f32 plane_signed_dist(V3 p, V3 a, V3 b, V3 c);

f32 v2_falloff(V2 p, V2 center, f32 radius, f32 max);
f32 v3_falloff(V3 p, V3 center, f32 radius, f32 max);

V3 v3_bezier2(V3 p0, V3 p1, V3 p2, f32 t);
V3 v3_bezier3(V3 p0, V3 p1, V3 p2, V3 p3, f32 t);

V2 ndc_to_screen(V2 ndc);
V2 screen_to_ndc(V2 p);
b32 world_to_screen(M4x4 proj_view, V3 p, V2* out, f32* out_depth = nil);
V3 screen_to_world(M4x4 inv_view_proj, V2 p, f32 ndc_z);
Ray screen_to_ray(M4x4 inv_view_proj, V3 pos, V2 p);
b32 ray_plane(Ray r, V3 plane_p, V3 plane_n, V3* out_hit);
b32 screen_to_ground(M4x4 inv_view_proj, V3 pos, V2 p, f32 ground_y, V3* out_hit);

Frustum frustum_from_viewproj(M4x4 m);
b32 frustum_intersects_sphere(Frustum f, V3 c, f32 r);
b32 frustum_intersects_aabb(Frustum f, Rng3 aabb);

////////////////////////////////////////////////////////////////////////
// Vector2
no_debug V2  operator+(V2 a, V2 b);
no_debug V2  operator-(V2 a, V2 b);
no_debug V2  operator*(V2 v, f32 scalar);
no_debug V2  operator*(f32 scalar, V2 v);
no_debug V2  operator/(V2 v, f32 scalar);
no_debug V2  operator+=(V2& a, V2 b);
no_debug V2  operator-=(V2& a, V2 b);
no_debug V2  operator*=(V2& v, f32 scalar);
no_debug V2  operator/=(V2& v, f32 scalar);
no_debug b32 operator==(V2 a, V2 b);
no_debug b32 operator!=(V2 a, V2 b);
no_debug V2  operator-(V2 v);

no_debug b32 operator==(V2u a, V2u b);
no_debug b32 operator!=(V2u a, V2u b);

no_debug V2  v2_abs(V2 v);
no_debug V2  v2_min(V2 a, V2 b);
no_debug V2  v2_max(V2 a, V2 b);
no_debug V2  v2_clamp(V2 min, V2 v, V2 max);
no_debug V2  v2_sign(V2 v);
no_debug V2  v2_invert(V2 v);
no_debug V2b v2_greater(V2 a, V2 b);
no_debug V2b v2_less(V2 a, V2 b);
no_debug b32 v2_greater_all(V2 a, V2 b);
no_debug b32 v2_less_all(V2 a, V2 b);
no_debug b32 v2_greater_any(V2 a, V2 b);
no_debug b32 v2_less_any(V2 a, V2 b);
no_debug V2  v2_swizzle(V2 v, u32 x, u32 y);
no_debug V3  v2_swizzle(V2 v, u32 x, u32 y, u32 z);

no_debug f32 v2_len(V2 v);
no_debug f32 v2_len_sqr(V2 v);
no_debug V2  v2_norm(V2 v);
no_debug f32 v2_dist(V2 a, V2 b);
no_debug f32 v2_dist_sqr(V2 a, V2 b);
no_debug f32 v2_dot(V2 a, V2 b);
no_debug f32 v2_cross(V2 a, V2 b);
no_debug V2  v2_lerp(V2 a, V2 b, f32 t);
no_debug V2  v2_hadamard(V2 a, V2 b);
no_debug V2  v2_hadamard_div(V2 a, V2 b);
no_debug V2  v2_project(V2 v, V2 dir);
no_debug V2  v2_project_on_unit(V2 v, V2 dir);
no_debug f32 v2_project_len(V2 v, V2 dir);
no_debug V2  v2_reject(V2 v, V2 dir);
no_debug V2  v2_reject_on_unit(V2 v, V2 dir);
no_debug V2  v2_reflect(V2 v, V2 norm);
no_debug f32 v2_angle(V2 a, V2 b);
no_debug f32 v2_angle(V2 v);
no_debug V2  v2_from_angle(f32 rad);

V2 v2_approach(V2 current, V2 target, f32 step);
V2 v2_clamp_len(f32 min, V2 v, f32 max);
V2 v2_bounce(V2 v, V2 normal, f32 restitution);

no_debug V2  v2_flip_y(V2 v);
no_debug V2  v2_remap_01_to_11(V2 pos, V2 range);
no_debug f32 v2_line_angle(V2 start, V2 end);
no_debug V2  v2_cw90(V2 v);
no_debug V2  v2_ccw90(V2 v);
no_debug V2  v2_rotate(V2 v, f32 sine, f32 cosine);
no_debug V2  v2_rotate(V2 v, f32 rad);
no_debug V2  v2_rotate_around(V2 v, V2 pivot, f32 rad);

////////////////////////////////////////////////////////////////////////
// Vector3
no_debug V3  operator+(V3 a, V3 b);
no_debug V3  operator-(V3 a, V3 b);
no_debug V3  operator*(V3 v, f32 scalar);
no_debug V3  operator*(f32 scalar, V3 v);
no_debug V3  operator/(V3 v, f32 scalar);
no_debug V3  operator+=(V3& a, V3 b);
no_debug V3  operator-=(V3& a, V3 b);
no_debug V3  operator*=(V3& v, f32 scalar);
no_debug V3  operator/=(V3& v, f32 scalar);
no_debug b32 operator==(V3 a, V3 b);
no_debug b32 operator!=(V3 a, V3 b);
no_debug V3  operator-(V3 v);

no_debug b32 operator==(V3u a, V3u b);

no_debug V3  v3_abs(V3 v);
no_debug V3  v3_min(V3 a, V3 b);
no_debug V3  v3_max(V3 a, V3 b);
no_debug V3  v3_clamp(V3 min, V3 v, V3 max);
no_debug V3  v3_sign(V3 v);
no_debug V3  v3_invert(V3 v);
no_debug b32 v3_equal(V3 a, V3 b);
no_debug V3b v3_greater(V3 a, V3 b);
no_debug V3b v3_less(V3 a, V3 b);
no_debug b32 v3_greater_all(V3 a, V3 b);
no_debug b32 v3_less_all(V3 a, V3 b);
no_debug b32 v3_greater_any(V3 a, V3 b);
no_debug b32 v3_less_any(V3 a, V3 b);
no_debug V2  v3_swizzle(V3 v, u32 x, u32 y);
no_debug V3  v3_swizzle(V3 v, u32 x, u32 y, u32 z);

no_debug f32 v3_len(V3 v);
no_debug f32 v3_len_sqr(V3 v);
no_debug V3  v3_norm(V3 v);
no_debug f32 v3_dist(V3 a, V3 b);
no_debug f32 v3_dist_sqr(V3 a, V3 b);
no_debug f32 v3_dot(V3 a, V3 b);
no_debug V3  v3_cross(V3 a, V3 b);
no_debug V3  v3_lerp(V3 a, V3 b, f32 t);
no_debug V3  v3_hadamard(V3 a, V3 b);
no_debug V3  v3_hadamard_div(V3 a, V3 b);
no_debug V3  v3_project(V3 a, V3 b);
no_debug V3  v3_project_on_norm(V3 a, V3 b);
no_debug f32 v3_len_projection(V3 a, V3 b);
no_debug V3  v3_reject(V3 a, V3 b);
no_debug V3  v3_reject_on_norm(V3 a, V3 b);
no_debug V3  v3_reflect(V3 v, V3 normal);
no_debug f32 v3_angle(V3 a, V3 b);

V3 v3_approach(V3 current, V3 target, f32 step);
V3 v3_clamp_len(f32 min, V3 v, f32 max);
V3 v3_bounce(V3 v, V3 normal, f32 restitution);

no_debug V3 v3_pos_from_mat4(M4x4 mat);
no_debug V3 v3_rotate_x(V3 v, f32 rad);
no_debug V3 v3_rotate_y(V3 v, f32 rad);
no_debug V3 v3_rotate_z(V3 v, f32 rad);
V3 v3_rotate_around_pivot(V3 pos, V3 pivot, V4 q);

V3 v3_barycentric(V3 p, V3 a, V3 b, V3 c);
V3 v3_perpendicular(V3 v);
V3 v3_rotate_around_axis(V3 v, V3 axis, f32 rad);
V3 v3_refract(V3 v, V3 n, f32 r);

////////////////////////////////////////////////////////////////////////
// Vector4
no_debug V4  operator+(V4 a, V4 b);
no_debug V4  operator-(V4 a, V4 b);
no_debug V4  operator*(V4 v, f32 scalar);
no_debug V4  operator*(f32 scalar, V4 v);
no_debug V4  operator/(V4 v, f32 scalar);
no_debug V4  operator+=(V4& a, V4 b);
no_debug V4  operator-=(V4& a, V4 b);
no_debug V4  operator*=(V4& v, f32 scalar);
no_debug V4  operator/=(V4& v, f32 scalar);
no_debug V4  operator-(V4 v);

no_debug V4  v4_abs(V4 v);
no_debug V4  v4_set_w(V4 v, f32 w);
no_debug V4  v4_min(V4 a, V4 b);
no_debug V4  v4_max(V4 a, V4 b);
no_debug V4  v4_invert(V4 v);
no_debug b32 v4_equal(V4 a, V4 b);

no_debug f32 v4_len(V4 v);
no_debug f32 v4_len_sqr(V4 v);
no_debug V4  v4_norm(V4 v);
no_debug f32 v4_dist(V4 a, V4 b);
no_debug f32 v4_dist_sqr(V4 a, V4 b);
no_debug f32 v4_dot(V4 v);
no_debug V4  v4_lerp(V4 a, V4 b, f32 t);
no_debug V4  v4_hadamard(V4 a, V4 b);

Transform transform_mul(Transform a, Transform b);
V3 transform_point(Transform t, V3 p);
V3 transform_inverse_point(Transform t, V3 p);
V3 transform_direction(Transform t, V3 v);

////////////////////////////////////////////////////////////////////////
// Quatornion
V3 quat_forward(V4 q);
V3 quat_back(V4 q);
V3 quat_right(V4 q);
V3 quat_up(V4 q);
V4 quat_conjugate(V4 q);
V4 quat_inverse(V4 q);
V4 quat_axis_angle(V3 axis, f32 rad);
V3 quat_rotate(V4 q, V3 v);
V4 quat_mul(V4 a, V4 b);
f32 quat_angle(V4 a, V4 b);
V4 quat_slerp(V4 a, V4 b, f32 t);
V4 quat_nlerp(V4 a, V4 b, f32 t);
V4 quat_rotate_towards(V4 a, V4 b, f32 max_rad);
V4 quat_from_to(V3 a, V3 b);
V4 quat_from_euler(V3 e);
V4 quat_look_rotation(V3 dir, V3 up);
V3 quat_rotate_point(V4 q, V3 point, V3 pivot);

////////////////////////////////////////////////////////////////////////
// M2x2
M2x2 operator*(M2x2 a, M2x2 b);
M2x2& operator*=(M2x2& a, M2x2 b);
V2 operator*(M2x2 mat, V2 v);
M2x2 m2x2_identity();
M2x2 m2x2_rotate(f32 rad);
M2x2 m2x2_scale(V2 scale);
M2x2 m2x2_inverse(M2x2 m);
M2x2 m2x2_scale_all_elements(M2x2 mat, f32 scale);

////////////////////////////////////////////////////////////////////////
// M3x2
M3x2 operator*(M3x2 a, M3x2 b);
M3x2& operator*=(M3x2 a, M3x2 b);
V2 operator*(M3x2 mat, V2 v);
M3x2 m3x2_identity();
M3x2 m3x2_translate(V2 pos);
M3x2 m3x2_scale(V2 scale);
M3x2 m3x2_rotate(f32 rad);
M3x2 m3x2_transform(V2 pos, V2 scale, f32 rad);

////////////////////////////////////////////////////////////////////////
// M3x3
M3x3 operator*(M3x3 a, M3x3 b);
M3x3& operator*=(M3x3& a, M3x3 b);
V3 operator*(M3x3 mat, V3 vec);
M3x3 m3x3_identity();
M3x3 m3x3_translate(V2 pos);
M3x3 m3x3_scale(V2 scale);
M3x3 m3x3_rotate(f32 rad);
M3x3 m3x3_inverse(M3x3 m);
M3x3 m3x3_scale_all_elements(M3x3 m, f32 scale);

////////////////////////////////////////////////////////////////////////
// M4x3
M4x3 operator*(M4x3 a, M4x3 b);
M4x3& operator*=(M4x3& a, M4x3 b);
V3 operator*(M4x3 mat, V3 v);
M4x3 m4x3_identity();
M4x3 m4x3_translate(V3 pos);
M4x3 m4x3_scale(V3 scale);
M4x3 m4x3_scale_translate(V3 scale, V3 pos);
M4x3 m4x3_transform(V3 scale, V3 pos, V4 q);
M4x3 m4x3_from_quat(V4 q);

////////////////////////////////////////////////////////////////////////
// M4x4
V3 m4x4_view_forward(M4x4 matrix);
V3 m4x4_view_backward(M4x4 matrix);
V3 m4x4_view_up(M4x4 matrix);
V3 m4x4_view_down(M4x4 matrix);
V3 m4x4_view_right(M4x4 matrix);
V3 m4x4_view_left(M4x4 matrix);

M4x4 operator*(M4x4 a, M4x4 b);
V4 operator*(M4x4 m, V4 v);
V3 operator*(M4x4 mat, V3 v);

M4x4 m4x4_translate(V3 pos);
M4x4 m4x4_scale(V3 scale);
M4x4 m4x4_scale_translate(V3 scale, V3 pos);
M4x4 m4x4_transform(V3 pos, V3 scale, V4 q);
M4x4 m4x4_transform(Transform trans);
M4x4 m4x4_mul_scalar(M4x4 mat, f32 scale);
M4x4 m4x4_rotate_x(f32 rad);
M4x4 m4x4_rotate_y(f32 rad);
M4x4 m4x4_rotate_z(f32 rad);
M4x4 m4x4_rotate_around_axis(V3 axis, f32 rad);
M4x4 m4x4_orthographic(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);
M4x4 m4x4_orthographic_inverse(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);
M4x4 m4x4_perspective(f32 fov_radians, f32 aspect_ratio, f32 near, f32 far);
M4x4 m4x4_perspective_inverse(f32 fov_rad, f32 aspect, f32 near, f32 far);
M4x4 m4x4_look_at(V3 pos, V3 target, V3 up = V3_UP);
M4x4 m4x4_look_at_inverse(V3 pos, V3 target, V3 up = V3_UP);
M4x4 m4x4_transpose(M4x4 matrix);
M4x4 m4x4_inverse(M4x4 matrix);
M4x4 m4x4_from_quat(V4 q);
M4x4 m4x4_from_euler(V3 e);
M4x4 m4x4_from_m4x3(M4x3 m);
M4x4 m4x4_inverse_rigid(M4x4 m);

///////////////////////////////////
// Dim1
Rng1u rng1u_shift(Rng1u r, u32 x);
Rng1u rng1u_pad(Rng1u r, u32 x);
u32 rng1u_center(Rng1u r);
b32 rng1u_contains(Rng1u r, u32 x);
u32 rng1u_dim(Rng1u r);
Rng1u rng1u_union(Rng1u a, Rng1u b);
Rng1u rng1u_intersect(Rng1u a, Rng1u b);
u32 rng1u_clamp(Rng1u r, u32 v);

Rng1i rng1i_shift(Rng1i r, i32 x);
Rng1i rng1i_pad(Rng1i r, i32 x);
i32 rng1i_center(Rng1i r);
b32 rng1i_contains(Rng1i r, i32 x);
i32 rng1i_dim(Rng1i r);
Rng1i rng1i_union(Rng1i a, Rng1i b);
Rng1i rng1i_intersect(Rng1i a, Rng1i b);
i32 rng1i_clamp(Rng1i r, i32 v);

Rng1u64 rng1u64_shift(Rng1u64 r, u64 x);
Rng1u64 rng1u64_pad(Rng1u64 r, u64 x);
u64 rng1u64_center(Rng1u64 r);
b32 rng1u64_contains(Rng1u64 r, u64 x);
u64 rng1u64_dim(Rng1u64 r);
Rng1u64 rng1u64_union(Rng1u64 a, Rng1u64 b);
Rng1u64 rng1u64_intersect(Rng1u64 a, Rng1u64 b);
u64 rng1u64_clamp(Rng1u64 r, u64 v);

Rng1 rng1_shift(Rng1 r, f32 x);
Rng1 rng1_pad(Rng1 r, f32 x);
f32 rng1_center(Rng1 r);
b32 rng1_contains(Rng1 r, f32 x);
f32 rng1_dim(Rng1 r);
Rng1 rng1_union(Rng1 a, Rng1 b);
Rng1 rng1_intersect(Rng1 a, Rng1 b);
b32 rng1_overlaps(Rng1 a, Rng1 b);
f32 rng1_clamp(Rng1 r, f32 v);

f32 rng1_lerp(Rng1 r, f32 t);
f32 rng1_unlerp(Rng1 r, f32 x);
f32 rng1_remap(f32 x, Rng1 from, Rng1 to);
Rng1 rng1_subrng(Rng1 r, Rng1 sub);
Rng1 rng1_subrng01(Rng1 r, Rng1 sub);
f32 rng1_align_center(Rng1 r, f32 size);

///////////////////////////////////
// Dim2
f32 rng2u_width(Rng2u r);
f32 rng2u_height(Rng2u r);

f32 rng2_width(Rng2 r);
f32 rng2_height(Rng2 r);
V2 rng2_top_right(Rng2 r);
V2 rng2_bot_left(Rng2 r);

Rng2 rng2_shift(Rng2 r, V2 x);
Rng2 rng2_pad(Rng2 r, V2 x);
V2 rng2_center(Rng2 r);
b32 rng2_contains(Rng2 r, V2 x);
V2 rng2_dim(Rng2 r);
Rng2 rng2_union(Rng2 a, Rng2 b);
Rng2 rng2_intersection(Rng2 a, Rng2 b);
b32 rng2_intersect(Rng2 a, Rng2 b);
V2 rng2_clamp(Rng2 r, V2 x);
Rng1 rng2_rng_x(Rng2 r);
Rng1 rng2_rng_y(Rng2 r);

Rng2 rng2_lerp(Rng2 a, Rng2 b, f32 t);
V2 rng2_remap(V2 p, Rng2 from, Rng2 to);
V2 rng2_remap(V2 p, V2 from, Rng2 to);
Rng2 rng2_remap(Rng2 r, Rng2 from, Rng2 to);
Rng2 rng2_remap(Rng2 r, V2 from, Rng2 to);
Rng2 rng2_make(V2 min, V2 size);             
Rng2 rng2_make_centered(V2 pos, V2 halfdim); 
Rng2 rng2_scale_centered(Rng2 r, V2 scale);  
Rng2 rng2_scale(Rng2 r, V2 scale);           
Rng2 rng2_subrng_x(Rng2 r, Rng1 x);
Rng2 rng2_subrng_y(Rng2 r, Rng1 y);
Rng2 rng2_subrng_x01(Rng2 r, Rng1 sub);
Rng2 rng2_subrng_y01(Rng2 r, Rng1 sub);
Rng2 rng2_cut_left(Rng2* r, f32 amount);
Rng2 rng2_cut_right(Rng2* r, f32 amount);
Rng2 rng2_cut_top(Rng2* r, f32 amount);
Rng2 rng2_cut_bottom(Rng2* r, f32 amount);
void rng2_split_x(Rng2 r, f32 t, Rng2* left, Rng2* right);
void rng2_split_y(Rng2 r, f32 t, Rng2* top, Rng2* bottom);
Rng2 rng2_col(Rng2 r, i32 idx, i32 count);
Rng2 rng2_row(Rng2 r, i32 idx, i32 count);
Rng2 rng2_grid_cell(Rng2 r, i32 row, i32 col, i32 rows, i32 cols);
Rng2 rng2_align_dim_at_center(Rng2 r, V2 size);
Rng2 rng2_aspect_fit(Rng2 r, Rng2 fit);
Rng2 rng2_top(Rng2 r, f32 height);
Rng2 rng2_bottom(Rng2 r, f32 height);
Rng2 rng2_left(Rng2 r, f32 width);
Rng2 rng2_right(Rng2 r, f32 width);

///////////////////////////////////
// Dim3
Rng3 rng3_shift(Rng3 r, V3 x);
Rng3 rng3_pad(Rng3 r, f32 x);
V3 rng3_center(Rng3 r);
b32 rng3_contains(Rng3 r, V3 x);
V3 rng3_dim(Rng3 r);
Rng3 rng3_union(Rng3 a, Rng3 b);
Rng3 rng3_intersection(Rng3 a, Rng3 b);
V3 rng3_clamp(Rng3 r, V3 x);

Rng3 rng3_make(V3 min, V3 size);
Rng3 rng3_make_centered(V3 pos, V3 halfdim);
Rng3 rng3_scale_centered(Rng3 r, V3 scale);
Rng3 rng3_scale(Rng3 r, f32 scale);
Rng3 rng3_scale(Rng3 r, V3 scale);
f32 rng3_radius(Rng3 r);
Rng3 rng3_empty();
void rng3_push(Rng3& r, V3 p);
Rng3 rng3_transform(Rng3 r, M4x4 m);

////////////////////////////////////////////////////////////////////////
// Ease
f32 smoothstep(f32 t);
f32 smootherstep(f32 t);

f32 ease_quad_in(f32 t);
f32 ease_quad_out(f32 t);
f32 ease_quad_in_out(f32 t);

f32 ease_cube_in(f32 t);
f32 ease_cube_out(f32 t);
f32 ease_cube_in_out(f32 t);

f32 ease_quart_in(f32 t);
f32 ease_quart_out(f32 t);
f32 ease_quart_in_out(f32 t);

f32 ease_quint_in(f32 t);
f32 ease_quint_out(f32 t);
f32 ease_quint_in_out(f32 t);

f32 ease_sin_in(f32 t);
f32 ease_sin_out(f32 t);
f32 ease_sin_in_out(f32 t);

f32 ease_circ_in(f32 t);
f32 ease_circ_out(f32 t);
f32 ease_circ_in_out(f32 t);

f32 ease_exp_in(f32 t);
f32 ease_exp_out(f32 t);
f32 ease_exp_in_out(f32 t);

f32 ease_elastic_in(f32 t);
f32 ease_elastic_out(f32 t);
f32 ease_elastic_in_out(f32 t);

f32 ease_back_in(f32 t);
f32 ease_back_out(f32 t);
f32 ease_back_in_out(f32 t);

f32 ease_bounce_in(f32 t);
f32 ease_bounce_out(f32 t);
f32 ease_bounce_in_out(f32 t);

////////////////////////////////////////////////////////////////////////
// Time
i32 time_cycle(f32 t, f32 period, f32 offset = 0);
f32 time_phase(f32 t, f32 period, f32 offset = 0);
f32 time_cycle_time(f32 t, f32 period, f32 offset = 0);

f32 time_cycle_start(u32 cycle, f32 period, f32 offset = 0);
f32 time_prev_boundary(f32 t, f32 period, f32 offset = 0);
f32 time_next_boundary(f32 t, f32 period, f32 offset = 0);
f32 time_since_boundary(f32 t, f32 period, f32 offset = 0);
f32 time_until_boundary(f32 t, f32 period, f32 offset = 0);

u32 time_ticks(f32 t, f32 dt, f32 period, f32 offset = 0);
b32 time_tick (f32 t, f32 dt, f32 period, f32 offset = 0);

b32 time_crossed(f32 t, f32 dt, f32 timestamp);

f32 time_progress  (f32 t, f32 start, f32 duration);
f32 time_progress01(f32 t, f32 start, f32 duration);
f32 time_progress_staggered(f32 t, f32 start, f32 duration, i32 index, f32 stagger);

f32 wave_triangle(f32 phase);
f32 wave_smooth  (f32 phase);
f32 wave_sine    (f32 phase);
f32 wave_square  (f32 phase, f32 duty = 0.5f);

f32 time_triangle(f32 t, f32 period, f32 offset = 0);
f32 time_smooth  (f32 t, f32 period, f32 offset = 0);
f32 time_sine    (f32 t, f32 period, f32 offset = 0);
b32 time_square  (f32 t, f32 period, f32 duty = 0.5, f32 offset = 0);

f32 time_ping_pong(f32 t, f32 duration, f32 offset = 0);
b32 frame_every(u32 frame, u32 n, u32 offset = 0);

u32 time_anim_frame(f32 t, f32 fps, u32 count, f32 start = 0);
u32 time_anim_frame_once(f32 t, f32 fps, u32 count, f32 start = 0);

b32 time_now_tick(f32 period);

////////////////////////////////////////////////////////////////////////
// @Mem
#define DEFAULT_ALIGNMENT 	  8
#define DEFAULT_RESERVE_SIZE (64*MB)
#define DEFAULT_COMMIT_SIZE  (4*KB)
#define ALLOC_HEADER_GUARD   0xA110C8
#define DEALLOC_HEADER_GUARD 0xDE1E7E

#if BUILD_ASAN
	#define mem_guard_alloc(d, z)   mem_set(d, 0xA1, z)
	#define mem_guard_dealloc(d, z) mem_set(d, 0xDE, z)
#else
	#define mem_guard_alloc(d, c)
	#define mem_guard_dealloc(d, c)
#endif

enum AllocatorType {
	AllocatorType_Arena = 1,
	AllocatorType_Pow2,
	AllocatorType_Tlsf,
};

struct Allocator {
	AllocatorType type;
	void* ctx;
};

////////////////////////////////////////////////////////////////////////
// Arena
struct ArenaParams {
	String name;
	String file;
	u32 line;
	u64 reserve_size;
	u64 commit_size;
	b32 lock;
};

struct Arena {
	u8* base;
	u64 cmt_size;
	u64 pos;
	u64 cmt;
	u64 res;
	b32 lock;
	Mutex mutex;
	operator Allocator() { return {.type = AllocatorType_Arena, .ctx = this}; }
};

struct Temp {
	Arena* arena;
	u64 pos;
};

#define arena_make(...) arena__make(ArenaParams{.reserve_size = DEFAULT_RESERVE_SIZE, .commit_size = DEFAULT_COMMIT_SIZE, .name = __func__, .file = __FILE__, .line = __LINE__, __VA_ARGS__})
Arena arena__make(ArenaParams params);
void arena_destroy(Arena arena);
void arena_release_to(Arena& a, u64 pos);
void arena_clear(Arena& arena);

Temp temp_begin(Arena* arena);
void temp_end(Temp temp);

////////////////////////////////////////////////////////////////////////
// Pow2Alloc
#define POW2_ALLOC_MIN_SHIFT 3
#define POW2_ALLOC_MIN_SIZE (1 << POW2_ALLOC_MIN_SHIFT)
#define POW2_ALLOC_CLASS_COUNT 12

struct Pow2AllocNode {
	Pow2AllocNode* next;
};

struct Pow2Alloc {
	Arena arena;
	Pow2AllocNode pools[POW2_ALLOC_CLASS_COUNT];
	b32 lock;
	Mutex mutex;
	no_debug operator Allocator() { return {.type = AllocatorType_Pow2, .ctx = this};}
};

#define pow2_alloc_make(...) pow2_alloc__make(ArenaParams{.reserve_size = DEFAULT_RESERVE_SIZE, .commit_size = DEFAULT_COMMIT_SIZE, .name = __func__, .file = __FILE__, .line = __LINE__, __VA_ARGS__})
Pow2Alloc pow2_alloc__make(ArenaParams params);
void pow2_alloc_destroy(Pow2Alloc alloc);
void pow2_alloc_clear(Pow2Alloc& alloc);

////////////////////////////////////////////////////////////////////////
// TLSF
#define TLSF_HDR 16u
#define TLSF_MIN_BLOCK 32u
#define TLSF_SL_BITS 5
#define TLSF_SL_COUNT (1u << TLSF_SL_BITS)
#define TLSF_FL_SHIFT (TLSF_SL_BITS + 4) // 4 = log2(16 byte granularity)
#define TLSF_SMALL (1ull << TLSF_FL_SHIFT) // below this: linear classes, step 16
#define TLSF_FL_COUNT 32u
#define TLSF_MAX_HEAP (1ull << 40) // largest block class

struct TlsfBlock {
	TlsfBlock* prev_phys;
	u64 size;
	TlsfBlock* next_free;
	TlsfBlock* prev_free;
};

struct Tlsf {
	Arena arena;
	u32 fl_bitmap;
	u32 sl_bitmap[TLSF_FL_COUNT];
	TlsfBlock* heads[TLSF_FL_COUNT][TLSF_SL_COUNT];
	b32 lock;
	Mutex mutex;
	no_debug operator Allocator() { return {.type = AllocatorType_Tlsf, .ctx = this}; }
};

#define tlsf_make(...) tlsf__make(ArenaParams{.reserve_size = DEFAULT_RESERVE_SIZE, .commit_size = DEFAULT_COMMIT_SIZE, .name = __func__, .file = __FILE__, .line = __LINE__, __VA_ARGS__})
Tlsf tlsf__make(ArenaParams params);
void tlsf_destroy(Tlsf& t);
void tlsf_clear(Tlsf& t);

////////////////////////////////////////////////////////////////////////
// TLSFOOB
#define TLSF_OOB_SL_BITS 5
#define TLSF_OOB_SL_COUNT (1u << TLSF_OOB_SL_BITS)
#define TLSF_OOB_FL_COUNT (32u - TLSF_OOB_SL_BITS + 1u)
#define TLSF_OOB_NIL 0
#define TLSF_OOB_FALLBACK_SCAN 8

enum {
	TlsfOOBNodeUnused,
	TlsfOOBNodeUsed,
	TlsfOOBNodeFree,
};

struct TlsfOOBNode {
	u32 off, size;
	u32 prev_phys, next_phys;
	u32 prev_free, next_free;
	u32 state;
};

struct TlsfOOB {
	u32 size;
	u32 free_size;
	u32 fl_bitmap;
	u32 sl_bitmap[TLSF_OOB_FL_COUNT];
	u32 heads[TLSF_OOB_FL_COUNT][TLSF_OOB_SL_COUNT];
	Slice<TlsfOOBNode> nodes; // we write to 0 node garbage
	u32 node_stack;
};

struct TlsfOOBHandle {
	u32 offset;
	u32 node;
};

TlsfOOB tlsf_oob_make(u32 size, Slice<TlsfOOBNode> nodes);
void tlsf_oob_clear(TlsfOOB& t);
TlsfOOBHandle tlsf_oob_alloc(TlsfOOB& t, u32 size, u32 align);
void tlsf_oob_free(TlsfOOB& t, u32 idx);

u8*  mem_alloc(Allocator alloc, u64 size, u64 align = DEFAULT_ALIGNMENT);
u8*  mem_alloc_zero(Allocator alloc, u64 size, u64 align = DEFAULT_ALIGNMENT);
u8*  mem_realloc(Allocator alloc, void* ptr, u64 old_size, u64 new_size, u64 align = DEFAULT_ALIGNMENT);
u8*  mem_realloc_zero(Allocator alloc, void* ptr, u64 old_size, u64 new_size, u64 align = DEFAULT_ALIGNMENT);
void mem_free(Allocator alloc, void* ptr, u64 size);

#define mem_realloc_array(a, ptr, old_c, c)      (typeof(ptr))mem_realloc((a), (ptr), sizeof(*(ptr))*(old_c), sizeof(*(ptr))*(c), alignof(*(ptr)))
#define mem_realloc_array_zero(a, ptr, old_c, c) (typeof(ptr))mem_realloc_zero((a), (ptr), sizeof(*(ptr))*(old_c), sizeof(*(ptr))*(c), alignof(*(ptr)))
#define push_buffer(a, z, ...)           mem_alloc(a,      z, ##__VA_ARGS__)
#define push_buffer_zero(a, z, ...)      mem_alloc_zero(a, z, ##__VA_ARGS__)
#define push_struct(a, T)            (T*)mem_alloc(a,      sizeof(T),     alignof(T))
#define push_struct_zero(a, T)       (T*)mem_alloc_zero(a, sizeof(T),     alignof(T))
#define push_array(a, T, c)          (T*)mem_alloc(a,      sizeof(T)*(c), alignof(T))
#define push_array_zero(a, T, c)     (T*)mem_alloc_zero(a, sizeof(T)*(c), alignof(T))

template<typename T> Slice<T> slice_clone(Allocator alloc, Slice<T> slice) {
	T* data = push_array(alloc, T, slice.count);
	mem_copy_array(data, slice.data, slice.count);
	return {data, slice.count};
}
#define push_slice(a, T, c) Slice{push_array(a, T, c), c}
#define push_slice_zero(a, T, c) Slice{push_array_zero(a, T, c), c}
#define push_buffer_slice(a, z) Slice{push_buffer(a, z), z}

#define alloca_array(T, c) (T*)alloca_with_align(sizeof(T) * (c), alignof(T))
#define alloca_slice(T, c) Slice{alloca_array(T, c), c}

#define SoA_push_field(ptr) {(void**)(&ptr), sizeof(*ptr), alignof(*ptr)}

struct SoA_Field {
	void** dst_ptr;
	u32 elem_size;
	u32 align;
};

u64 mem_soa_size(u32 count, Slice<SoA_Field> fields);
u8* mem_alloc_soa(Allocator alloc, u32 count, Slice<SoA_Field> fields);
u8* mem_realloc_soa(Allocator alloc, u32 old_count, u32 new_count, Slice<SoA_Field> fields);
u8* mem_alloc_soa_zero(Allocator alloc, u32 count, Slice<SoA_Field> fields);
u8* mem_realloc_soa_zero(Allocator alloc, u32 old_count, u32 new_count, Slice<SoA_Field> fields);

u64 offset_push(u64& offset, u64 size, u64 align = 1);

struct MemFormatSize {
	String format;
	u32 format_id;
	f32 size;
};
MemFormatSize mem_format_size(f32 value);

////////////////////////////////////////////////////////////////////////
// @TCTX
struct TCTX {
	Arena arenas[2];
	u32 id;
};

void tctx_init();
Temp tctx_get_scratch();
Temp tctx_get_scratch_conflict(Allocator conflict);
struct Scratch {
	Temp temp;
	Scratch()  { temp = tctx_get_scratch(); }
	no_debug Scratch(Allocator conflict) { temp = tctx_get_scratch_conflict(conflict); }
	no_debug ~Scratch() { temp_end(temp); }
	no_debug operator Allocator() { return {.type = AllocatorType_Arena, .ctx = temp.arena}; }
};

////////////////////////////////////////////////////////////////////////
// @Str
struct DString {
	u8* str;
	u32 pos;
	u32 cap;
	Allocator alloc;
	operator String();
};

struct StringNode {
	StringNode* next;
	String string;
};

struct StringList {
	StringNode* first;
	StringNode* last;
	u32 node_count;
	u32 total_size;
};

Slice<u8> dstr_slice(DString dstr);
DString dstr_make(Allocator alloc);
void dstr_clear(DString& a);
void dstr_push(DString& a, String s);
void dstr_pushf(DString& a, String fmt, ...);

u64 cstr_len(const void* c);
#define str_varg(s) ((s).size, ((s).str))
#define S(s) String{(u8*)(s), sizeof(s)-1}

////////////////////////////////////////////////////////////////////////
// String <=> Integer Conversions
u32 str_u32_len(u32 x);
u32 str_u64_len(u64 x);
u32 str_write_u32(u8* dest, u32 x);
u32 str_write_u64(u8* dest, u64 x);
u32 str_i32_len(i32 x);
u32 str_i64_len(i64 x);
u32 str_write_i32(u8* dest, i32 x);
u32 str_write_i64(u8* dest, i64 x);
u32 str_f32_len(f32 x, u32 precision);
u32 str_f64_len(f64 x, u32 precision);
u32 str_write_f32(u8* dest, f32 value, u32 precision);
u32 str_write_f64(u8* dest, f64 value, u32 precision);
void str_write_u64_hex(u8* dest, u64 value, b32 upper);

u64 u64_from_str(String str);
i64 i64_from_str(String str);
f64 f64_from_str(String str);
u32 u32_from_str(String str);
i32 i32_from_str(String str);
f32 f32_from_str(String str);

u32 str_fmt(u8* buf, u32 cap, String fmt, VaList argc);

////////////////////////////////////////////////////////////////////////
// Character Classification & Conversion Functions
b32 char_is_space(u8 c);
b32 char_is_newline(u8 c);
b32 char_is_ws(u8);
b32 char_is_upper(u8 c);
b32 char_is_lower(u8 c);
b32 char_is_alpha(u8 c);
b32 char_is_slash(u8 c);
b32 char_is_digit(u8 c);
u8 char_to_lower(u8 c);
u8 char_to_upper(u8 c);
u8 char_to_correct_slash(u8 c);
b32 char_is_number_cont(u8 c);

////////////////////////////////////////////////////////////////////////
// String Constructors
String str_make(Bytes str);
String str_range(u8* first, u8* one_past_last);
String str_cstr(const char* str);

////////////////////////////////////////////////////////////////////////
// String Stylization
String str_to_upper(Allocator arena, String string);
String str_to_lower(Allocator arena, String string);

////////////////////////////////////////////////////////////////////////
// String Matching
b32 str_match(String str0, String str1);
b32 str_matchi(String str0, String str1);
u64 str_find_needle(String string, String needle);
b32 str_ends_with(String string, String end);

////////////////////////////////////////////////////////////////////////
// String Slicing
String str_substr(String str, Rng1u range);
String str_prefix(String str, u64 size);
String str_skip(String str, u64 amt);
String str_postfix(String str, u64 size);
String str_chop(String str, u64 amt);

////////////////////////////////////////////////////////////////////////
// String Formatting & Copying
String str_cat(Allocator arena, String s1, String s2);
String str_copy(Allocator arena, String s);
String strfv(Allocator arena, String fmt, VaList args);
String strf(Allocator arena, String fmt, ...);

////////////////////////////////////////////////////////////////////////
// String List Construction Functions
StringNode* str_list_push_node(StringList&, StringNode* node);
StringNode* str_list_push(Allocator arena, StringList& list, String string);
StringNode* str_list_pushf(Allocator arena, StringList& list, String fmt, ...);

////////////////////////////////////////////////////////////////////////
// String utils
String str_next_word(String line, u32& pos);
String str_trim(String string);
i32 str_index_of_char(String str, u8 c);
#define str_copy_alloca(s) ({u8* buf = alloca(s.size); mem_copy(buf, s.str, s.size+1); buf[s.size] = 0; buf;})

////////////////////////////////////////////////////////////////////////
// String Path Helpers
// one/two/three -> one/two
String str_chop_last_slash(String s);

// one/two/three -> one/two/
String str_chop_past_last_slash(String s);

// one/two/three -> two/three
String str_skip_slash(String s);

// one/two/three -> three
String str_skip_last_slash(String s);

// name.fmt -> name
String str_chop_last_dot(String s);

// name.fmt -> fmt
String str_skip_last_dot(String s);

////////////////////////////////////////////////////////////////////////
// Wchar stuff
u64 wchar_to_char(char* out, const wchar_t* in, u64 out_size);
String push_str_wchar(Allocator arena, const wchar_t* in, u32 wchar_length);

////////////////////////////////////////////////////////////////////////
// @Containers
const u32 DEFAULT_CAPACITY = 8;
const u32 DEFAULT_RESIZE_FACTOR = 2;

template<typename T, i32 N> struct Array {
	u32 count;
	T data[N];
	T& operator[](u32 idx) {
		Assert(idx < N);
		return data[idx];
	}
	T* begin() { return data; }
	T* end()   { return data + count; }
};
template<typename T, i32 N> no_debug Slice<T> slice(Array<T, N>& a) { return {a.data, a.count}; }
template<typename T, i32 N> u32 array_push_empty(Array<T, N>& a) {
	Assert(a.count < N);
	return a.count++;
}
template<typename T, i32 N> u32 array_push(Array<T, N>& a, T e) {
	Assert(a.count < N);
	a.data[a.count] = e;
	return a.count++;
}
template<typename T, i32 N> u32 array_push_elems(Array<T, N>& a, Slice<T> elems) {
	Assert(a.count + elems.count <= N);
	mem_copy_array(a.data + a.count, elems.data, elems.count);
	u32 res = a.count;
	a.count += elems.count;
	return res;
}
template<typename T, i32 N> void array_swap_remove(Array<T, N>& a, u32 idx) {
	Assert(idx < a.count);
	a.data[idx] = a.data[--a.count];
}
template<typename T, i32 N> void array_clear(Array<T, N>& a) { a.count = 0; }
template<typename T, i32 N> T array_pop(Array<T, N>& a) 	{ Assert(a.count); return a.data[--a.count]; }
template<typename T, i32 N> T array_back(Array<T, N>& a) { Assert(a.count); return a.data[a.count-1]; }

///////////////////////////////////
// Darray
template <typename T> struct DArray {
	u32 count;
	u32 cap;
	Allocator alloc;
	T* data;
	T& operator[](u32 idx) {
		Assert(idx < cap);
		return data[idx];
	}
	T* begin() { return data; }
	T* end()   { return data + count; }
};
template<typename T> Slice<T> no_debug slice(DArray<T>& a) { return {a.data, a.count}; }
template<typename T> DArray<T> array_make(Allocator alloc) { return {.alloc = alloc}; }
template<typename T> void array_destroy(DArray<T>& a) { mem_free(a.alloc, a.data); }
template<typename T> void array_reserve(DArray<T>& a, u32 min_cap) {
	if(min_cap <= a.cap) return;
	u32 new_cap = Max3(a.cap * DEFAULT_RESIZE_FACTOR, min_cap, DEFAULT_CAPACITY);
	a.data = mem_realloc_array(a.alloc, a.data, a.cap, new_cap);
	a.cap = new_cap;
}
template<typename T> u32 array_push_empty(DArray<T>& a) {
	array_reserve(a, a.count + 1);
	return a.count++;
}
template<typename T> u32 array_push(DArray<T>& a, T e) {
	u32 i = array_push_empty(a);
	a.data[i] = e;
	return i;
}
template<typename T> void array_push_elems(DArray<T>& a, Slice<T> elems) {
	array_reserve(a, a.count + elems.count);
	mem_copy_array(a.data + a.count, elems.data, elems.count);
	a.count += elems.count;
}
template<typename T> T array_clone(DArray<T>& a, Allocator alloc) {
	DArray<T> res = {.alloc = alloc};
	array_push_elems(res, slice(a));
	return res;
}
template<typename T> void array_swap_remove(DArray<T>& a, u32 idx) {
	Assert(idx < a.count);
	a.data[idx] = a.data[--a.count];
}
template<typename T> void array_clear(DArray<T>& a) { a.count = 0; }
template<typename T> T array_pop(DArray<T>& a)  { Assert(a.count); return a.data[--a.count]; }
template<typename T> T array_back(DArray<T>& a) { Assert(a.count); return a.data[a.count-1]; }

////////////////////////////////////////////////////////////////////////
// SparseSet
template<typename T, i32 N> struct SparseSet {
	static constexpr i32 cap = N;
	u32 count;
	u32 sparse[N];
	u32 dense[N];
	T data[N];
};
template<typename T, i32 N, typename Handle> T& sparse_set_get(SparseSet<T, N>& a, Handle h) {
	Assert(h.idx < a.count);
	Assert(a.gens[h.idx]== id_generation(h.gen));
	u32 idx = a.sparse[h.idx];
	return a.data[idx];
}
template<typename T, i32 N, typename Handle> Handle sparse_set_push(SparseSet<T, N>& a, T elem) {
	Assert(a.count < a.cap);
	u32 idx = a.count++;
	a.sparse[idx] = idx;
	a.dense[idx] = idx;
	a.data[idx] = elem;
	Handle res = {idx, a.gens[idx]};
	return res;
}
template<typename T, i32 N, typename Handle> void sparse_set_remove(SparseSet<T, N>& a, Handle h) {
	Assert(h.idx < a.count);
	u32 idx_removed = a.sparse[h.idx];
	u32 idx_last = a.count - 1;
	a.data[idx_removed] = a.data[idx_last];
	u32 last_entity = a.dense[idx_last];
	a.sparse[last_entity] = idx_removed;
	a.dense[idx_removed] = last_entity;
	--a.count;
}

template<i32 N> struct SparseSetIdx {
	u32 count;
	u32 sparse[N];
	u32 dense[N];
};
template<i32 N> void sparse_set_push(SparseSetIdx<N>& a, u32 id) {
	Assert(a.count < N);
	a.sparse[id] = a.count;
	a.dense[a.count] = id;
	a.count++;
}
template<i32 N> void sparse_set_remove(SparseSetIdx<N>& a, u32 id) {
	Assert(id < N);
	u32 idx_removed = a.sparse[id];
	u32 idx_last = a.count - 1;
	u32 last_entity = a.dense[idx_last];
	a.sparse[last_entity] = idx_removed;
	a.dense[idx_removed] = last_entity;
	--a.count;
}

////////////////////////////////////////////////////////////////////////
// Pool
template<typename T, i32 N> struct Pool {
	static_assert(sizeof(T) >= 4);
	static constexpr i32 cap = N;
	u32 max_idx;
	T data[N];
};
template<typename T, i32 N> T& pool_get(Pool<T, N>& p, u32 idx) {
	Assert(idx > 0);
	return p.data[idx];
}
template<typename T, i32 N> u32 pool_push_empty(Pool<T, N>& p) {
	u32 idx = *(u32*)p.data;
	if(idx > 0) {
		*(u32*)p.data = *(u32*)&p.data[idx];
	} else {
		idx = ++p.max_idx;
		Assert(idx < p.cap);
	}
	return idx;
}
template<typename T, i32 N> u32 pool_push(Pool<T, N>& p, T a) {
	u32 idx = pool_push_empty(p);
	p.data[idx] = a;
	return idx;
}
template<typename T, i32 N> void pool_remove(Pool<T, N>& p, u32 idx) {
	*(u32*)&p.data[idx] = *(u32*)p.data;
	*(u32*)p.data = idx;
}
template<typename T, i32 N> void pool_clear(Pool<T, N>& p) {
	*(u32*)p.data = 0;
	p.max_idx = 0;
}

////////////////////////////////////////////////////////////////////////
// PoolGen
template<typename T, i32 N, typename Handle> struct PoolGen {
	static_assert(sizeof(T) >= 4);
	Pool<T, N> pool;
	u8 gens[N];
};
template<typename T, i32 N, typename Handle> T& pool_get(PoolGen<T, N, Handle>& p, Handle h) {
	Assert(pool_is_valid_handle(p, h));
	return p.pool.data[h.idx];
}
template<typename T, i32 N, typename Handle> Handle pool_push_empty(PoolGen<T, N, Handle>& p) {
	u32 idx = pool_push_empty(p.pool);
	return {idx, p.gens[idx]};
}
template<typename T, i32 N, typename Handle> Handle pool_push(PoolGen<T, N, Handle>& p, T a) {
	Handle h = pool_push_empty(p);
	p.pool.data[h.idx] = a;
	return h;
}
template<typename T, i32 N, typename Handle> void pool_remove(PoolGen<T, N, Handle>& p, Handle h) {
	Assert(pool_is_valid_handle(p, h));
	p.gens[h.idx]++;
	pool_remove(p.pool, h.idx);
}
template<typename T, i32 N, typename Handle> Handle pool_get_handle(PoolGen<T, N, Handle>& p, u32 idx) { return {idx, p.gens[idx]}; }
template<typename T, i32 N, typename Handle> void pool_clear(PoolGen<T, N, Handle>& p) { pool_clear(p.pool); }
template <typename T, i32 N, typename Handle> b32 pool_is_valid_handle(PoolGen<T, N, Handle>& p, Handle h) {
	if(h.idx == 0 || p.gens[h.idx] != h.gen) {
		return false;
	}
	return true;
}

///////////////////////////////////
// DPool
// template<typename T, typename Handle> struct DPool {
// 	static_assert(sizeof(T) >= 4);
// 	u32 head;
// 	u32 cap;
// 	u32 max_idx;
// 	Allocator alloc;
// 	T* data;
// 	u8* gens;
// };
// template<typename T, typename Handle> DPool<T, Handle> pool_make(Allocator alloc) {
// 	DPool<T, Handle> res = {
// 		.alloc = alloc,
// 	};
// 	return res;
// }
// template<typename T, typename Handle> T& pool_get(DPool<T, Handle>& p, Handle h) {
// 	Assert(pool_is_valid_handle(p, h));
// 	return p.data[h.idx];
// }
// template<typename T, typename Handle> void pool_grow(DPool<T, Handle>& p) {
// 	if(p.data) {
// 		u32 cap_old = p.cap;
// 		p.cap *= DEFAULT_RESIZE_FACTOR;
// 		SoA_Field fields[] = {
// 			SoA_push_field(p.data),
// 			SoA_push_field(p.gens),
// 		};
// 		mem_realloc_soa_zero(p.alloc, cap_old, p.cap, slice(fields));
// 	} else {
// 		p.cap = DEFAULT_CAPACITY;
// 		SoA_Field fields[] = {
// 			SoA_push_field(p.data),
// 			SoA_push_field(p.gens),
// 		};
// 		mem_alloc_soa_zero(p.alloc, p.cap, slice(fields));
// 	}
// }
// template<typename T, typename Handle> Handle pool_push_empty(DPool<T, Handle>& p) {
// 	u32 idx = p.head;
// 	if(idx > 0) {
// 		p.head = *(u32*)&p.data[idx];
// 	} else {
// 		idx = ++p.max_idx;
// 		if(idx >= p.cap) {
// 			pool_grow(p);
// 		}
// 	}
// 	Handle res = {idx, p.gens[idx]};
// 	return res;
// }
// template<typename T, typename Handle> Handle pool_push(DPool<T, Handle>& p, T a) {
// 	Handle h = pool_push_empty(p);
// 	p.data[h.idx] = a;
// 	return h;
// }
// template<typename T, typename Handle> void pool_remove(DPool<T, Handle>& p, Handle h) {
// 	Assert(pool_is_valid_handle(p, h));
// 	p.gens[h.idx]++;
// 	*(u32*)&p.data[h.idx] = p.head;
// 	p.head = h.idx;
// }
// template<typename T, typename Handle> u32 pool_clear(DPool<T, Handle>& p) {
// 	p.head = 0;
// 	p.max_idx = 0;
// 	mem_zero_array(p.data, p.max_idx);
// 	mem_zero_array(p.gens, p.max_idx);
// }
// template<typename T, typename Handle> b32 pool_is_valid_handle(DPool<T, Handle>& p, Handle h) {
// 	if(h.idx == 0 || p.gens[h.idx] != h.gen) {
// 		return false;
// 	}
// 	return true;
// }

////////////////////////////////////////////////////////////////////////
// Queue
template<typename T, i32 N> struct Queue {
	static constexpr u32 cap = N;
	u32 read;
	u32 write;
	T data[N];
};
template<typename T, i32 N> u32 queue_count(Queue<T, N>& q) { return q.write - q.read; }
template<typename T, i32 N> b32 queue_empty(Queue<T, N>& q) { return q.write == q.read; }
template<typename T, i32 N> b32 queue_clear(Queue<T, N>& q) { return q.read = q.write; }
template<typename T, i32 N> b32 queue_full(Queue<T, N>& q) { return q.write - q.read >= q.cap; }
template<typename T, i32 N> b32 queue_try_push(Queue<T, N>& q, T elem) {
	if(q.write - q.read >= q.cap) return false;
	q.data[q.write++ % q.cap] = elem;
	return true;
}
template<typename T, i32 N> b32 queue_try_pop(Queue<T, N>& q, T* out) {
	if(q.write == q.read) return false;
	*out = q.data[q.read++ % q.cap];
	return true;
}
template<typename T, i32 N> void queue_push(Queue<T, N>& q, T elem) {
	AssertOk(queue_try_push(q, elem));
}
template<typename T, i32 N> T queue_pop(Queue<T, N>& q) {
	T res;
	AssertOk(queue_try_pop(q, &res));
	return res;
}
template<typename T, i32 N> T queue_back(Queue<T, N>& q) {
	Assert(!queue_empty(q));
	return q.data[(q.write-1) % q.cap];
}
template<typename T, i32 N> T queue_front(Queue<T, N>& q) {
	Assert(!queue_empty(q));
	return q.data[(q.read) % q.cap];
}
template<typename T, i32 N> void queue_release(Queue<T, N>& q, u32 count) {
	Assert(count <= queue_count(q));
	q.read += count;
}
template<typename T, i32 N> void queue_release_to(Queue<T, N>& q, u32 pos) {
	Assert(pos >= q.read && pos <= q.write);
	q.read = pos;
}

template<typename T, i32 N> struct QueueSPSC {
	static constexpr u32 cap = N;
	alignas(64) u32 read;
	u32 cached_write;
	alignas(64) u32 write;
	u32 cached_read;
	T data[N];
};
template<typename T, i32 N> u32 queue_count(QueueSPSC<T, N>& q) { return atomic_load_explicit(&q.write, ATOMIC_ACQUIRE) - atomic_load_explicit(&q.read, ATOMIC_ACQUIRE); }
template<typename T, i32 N> u32 queue_empty(QueueSPSC<T, N>& q) { return queue_count(q) == 0; }
template<typename T, i32 N> void queue_clear(QueueSPSC<T, N>& q) {
	u32 w = atomic_load_explicit(&q.write, ATOMIC_ACQUIRE);
	q.cached_write = w;
	atomic_store_explicit(&q.read, w, ATOMIC_RELEASE);
}
template<typename T, i32 N> u32 queue_full(QueueSPSC<T, N>& q) { return queue_count(q) >= q.cap; }
template<typename T, i32 N> b32 queue_try_push(QueueSPSC<T, N>& q, T elem) {
	u32 w = atomic_load_explicit(&q.write, ATOMIC_RELAXED);
	if(w - q.cached_read >= q.cap) {
		q.cached_read = atomic_load_explicit(&q.read, ATOMIC_ACQUIRE);
		if(w - q.cached_read >= q.cap) return false;
	}
	q.data[w % q.cap] = elem;
	atomic_store_explicit(&q.write, w + 1, ATOMIC_RELEASE);
	return true;
}
template<typename T, i32 N> b32 queue_try_pop(QueueSPSC<T, N>& q, T* out) {
	u32 r = atomic_load_explicit(&q.read, ATOMIC_RELAXED);
	if(r == q.cached_write) {
		q.cached_write = atomic_load_explicit(&q.write, ATOMIC_ACQUIRE);
		if(r == q.cached_write) return false;
	}
	*out = q.data[r % q.cap];
	atomic_store_explicit(&q.read, r + 1, ATOMIC_RELEASE);
	return true;
}
template<typename T, i32 N> void queue_push(QueueSPSC<T, N>& q, T elem) {
	AssertOk(queue_try_push(q, elem));
}
template<typename T, i32 N> T queue_pop(QueueSPSC<T, N>& q) {
	T res;
	AssertOk(queue_try_pop(q, &res));
	return res;
}
template<typename T, i32 N> b32 queue_try_front(QueueSPSC<T, N>& q, T* out) {
	u32 r = atomic_load_explicit(&q.read, ATOMIC_RELAXED);
	if(r == q.cached_write) {
		q.cached_write = atomic_load_explicit(&q.write, ATOMIC_ACQUIRE);
		if(r == q.cached_write) return false;
	}
	*out = q.data[r % q.cap];
	return true;
}
template<typename T, i32 N> b32 queue_try_back(QueueSPSC<T, N>& q, T* out) {
 u32 w = atomic_load_explicit(&q.write, ATOMIC_RELAXED);
 if(w == q.cached_read) {
	 q.cached_read = atomic_load_explicit(&q.read, ATOMIC_ACQUIRE);
	 if(w == q.cached_read) return false;
 }
 *out = q.data[(w-1) % q.cap];
 return true;
}
template<typename T, i32 N> T queue_front(QueueSPSC<T, N>& q) {
	T res;
	AssertOk(queue_try_front(q, &res));
	return res;
}
template<typename T, i32 N> T queue_back(QueueSPSC<T, N>& q) {
	T res;
	AssertOk(queue_try_back(q, &res));
	return res;
}

template<typename T, i32 N> struct QueueMPMC {
	static constexpr u32 cap = N;
	struct Slot {
		T elem;
		u64 seq;
	};
	alignas(64) u64 read;
	alignas(64) u64 write;
	Slot data[N];
};
template<typename T, i32 N> QueueMPMC<T, N> queue_mpmc_make() {
	QueueMPMC<T, N> res = {};
	Loop(i, N) res.data[i].seq = i;
	return res;
}
template<typename T, i32 N> b32 queue_try_push(QueueMPMC<T, N>& q, T elem) {
	For {
		u64 write = atomic_load(&q.write);
		var& slot = q.data[write % q.cap];
		u64 seq = atomic_load(&slot.seq);
		i64 dif = i64(seq) - i64(write);
		if(dif == 0) {
			if(atomic_cmp_swap_weak(&q.write, &write, write+1)) {
				slot.elem = elem;
				atomic_store(&slot.seq, write+1);
				return true;
			}
		} else if(dif < 0) return false; // full
	}
}
template<typename T, i32 N> b32 queue_try_pop(QueueMPMC<T, N>& q, T* out) {
	For {
		u64 read = atomic_load(&q.read);
		var& slot = q.data[read % q.cap];
		u64 seq = atomic_load(&slot.seq);
		i64 dif = i64(seq) - i64(read+1);
		if(dif == 0) {
			if(atomic_cmp_swap_weak(&q.read, &read, read+1)) {
				T res = slot.elem;
				atomic_store(&slot.seq, read + N);
				*out = res;
				return true;
			}
		} else if(dif < 0) return false; // empty
	}
}
template<typename T, i32 N> void queue_push(QueueMPMC<T, N>& q, T elem) {
	AssertOk(queue_try_push(q, elem));
}
template<typename T, i32 N> T queue_pop(QueueMPMC<T, N>& q) {
	T res;
	AssertOk(queue_try_pop(q, &res));
	return res;
}

////////////////////////////////////////////////////////////////////////
// IdPool
// template<i32 N> struct IdPool {
// 	u32 count;
// 	static constexpr i32 cap = N;
// 	u32 ids[N];
// };
// template<i32 N> void id_pool_init(IdPool<N>& p)            { Loop(i, p.cap) p.ids[i] = i; }
// template<i32 N> u32 id_pool_push(IdPool<N>& p)             { Assert(p.count <= p.cap); return p.ids[p.count++]; }
// template<i32 N> void id_pool_remove(IdPool<N>& p, u32 id)  { p.ids[--p.count] = id; }
// template<i32 N> void id_pool_clear(IdPool<N>& p)           { Loop(i, p.cap) p.ids[i] = i; p.count = 0; }

// struct DIdPool {
// 	u32 count;
// 	u32 cap;
// 	u32* ids;
// 	Allocator alloc;
// };
// DIdPool id_pool_make(Allocator alloc);
// u32 id_pool_push(DIdPool& p);
// void id_pool_remove(DIdPool& p, u32 id);
// void id_pool_destroy(DIdPool& p);
// void id_pool_clear(DIdPool& p);

////////////////////////////////////////////////////////////////////////
// Map
#define HASH_TOMBSTONE U64_MAX
#define HASH_UNUSED 0
#define HASH_Assert(hash) Assert(hash != HASH_UNUSED && hash != HASH_TOMBSTONE)
template<typename V, i32 N> struct Map {
	u32 count;
	V data[N];
	u64 hashes[N];
};
template<typename T, i32 N> T* map_set(Map<T, N>& m, u64 hash, T val) {
	Assert(m.count < N*0.75f);
	HASH_Assert(hash);
	u64 idx = hash % N;
	For {
		if(m.hashes[idx] == hash) break;
		if(m.hashes[idx] == HASH_UNUSED || m.hashes[idx] == HASH_TOMBSTONE) break;
		idx = (idx + 1) % N;
	}
	m.hashes[idx] = hash;
	m.data[idx] = val;
	m.count++;
	return &m.data[idx];
}
template<typename T, i32 N> b32 map_get(Map<T, N>& m, u64 hash, T* out) {
	HASH_Assert(hash);
	u64 idx = hash % N;
	For {
		if(m.hashes[idx] == hash) {*out = m.data[idx]; return true;} 
		if(m.hashes[idx] == HASH_UNUSED) break;
		idx = (idx + 1) % N;
	}
	return false;
}
template<typename T, i32 N> T* map_get_ptr(Map<T, N>& m, u64 hash) {
	HASH_Assert(hash);
	u64 idx = hash % N;
	For {
		if(m.hashes[idx] == hash) return &m.data[idx];
		if(m.hashes[idx] == HASH_UNUSED) break;
		idx = (idx + 1) % N;
	}
	return nil;
}
template<typename T, i32 N> void map_remove(Map<T, N>& m, u64 hash) {
	HASH_Assert(hash);
	u64 idx = hash % N;
	For {
		if(m.hashes[idx] == hash) {m.hashes[idx] = HASH_TOMBSTONE; m.count--; return;}
		if(m.hashes[idx] == HASH_UNUSED) break;
		idx = (idx + 1) % N;
	}
}
template<typename T, i32 N> void map_clear(Map<T, N>& m) {
	m.count = 0;
	ArrayZero(m.hashes);
}
template<typename T, i32 N> b32 map_exists(Map<T, N>& m, u64 hash) {
	HASH_Assert(hash);
	u64 idx = hash % N;
	For {
		if(m.hashes[idx] == hash) return true;
		if(m.hashes[idx] == HASH_UNUSED) break;
		idx = (idx + 1) % N;
	}
	return false;
}

///////////////////////////////////
// DMap
// template<typename V> struct DMap {
// 	static constexpr f32 LF = 0.8;
// 	u32 count;
// 	u32 cap;
// 	Allocator alloc;
// 	V* data;
// 	u64* hashes;
// };
// template<typename V> DMap<V> map_make(Allocator alloc) {
// 	DMap<V> res = {
// 		.alloc = alloc,
// 	};
// 	return res;
// }
// template<typename T> void map_grow(DMap<T>& m) {
// 	if(m.data) {
// 		T* old_data = m.data;
// 		u64* old_hashes = m.hashes;
// 		u32 old_cap = m.cap;
// 		m.cap *= DEFAULT_RESIZE_FACTOR;
// 		SoA_Field fields[] = {
// 			SoA_push_field(m.data),
// 			SoA_push_field(m.hashes),
// 		};
// 		mem_alloc_soa(m.alloc, m.cap, slice(fields));
// 		Loop(i, old_cap) {
// 			if(old_hashes[i] != HASH_UNUSED && old_hashes[i] != HASH_TOMBSTONE) {
// 				map_set(m, old_hashes[i], old_data[i]);
// 			}
// 		}
// 		mem_free(m.alloc, old_data, mem_soa_size(old_cap, slice(fields)));
// 	} else {
// 		m.cap = DEFAULT_CAPACITY;
// 		SoA_Field fields[] = {
// 			SoA_push_field(m.data),
// 			SoA_push_field(m.hashes),
// 		};
// 		mem_alloc_soa(m.alloc, m.cap, slice(fields));
// 	}
// }
// template<typename T> T* map_set(DMap<T>& m, u64 hash, T val) {
// 	if(m.count >= m.cap*m.LF) map_grow(m);
// 	u64 idx = mod_pow2(hash, m.cap);
// 	while(m.hashes[idx] != HASH_UNUSED) {
// 		if(m.hashes[idx] == hash) break;
// 		idx = mod_pow2(idx + 1, m.cap);
// 	}
// 	m.hashes[idx] = hash;
// 	m.data[idx] = val;
// 	m.count++;
// 	return &m.data[idx];
// }
// template<typename T> b32 map_get(DMap<T>& m, u64 hash, T* out) {
// 	if(!m.data) return {};
// 	u64 idx = mod_pow2(hash, m.cap);
// 	Loop(i, m.cap) {
// 		if(m.hashes[idx] == hash) {
// 			*out = m.data[idx];
// 			return true;
// 		} 
// 		else if(m.hashes[idx] == HASH_UNUSED) break;
// 		idx = mod_pow2(idx + 1, m.cap);
// 	}
// 	return false;
// }
// template<typename T> void map_remove(DMap<T>& m, u64 hash) {
// 	u64 idx = mod_pow2(hash, m.cap);
// 	Loop(i, m.cap) {
// 		if(m.hashes[idx] == hash) {
// 			m.hashes[idx] = HASH_TOMBSTONE;
// 			m.count--;
// 			return;
// 		} else if(m.hashes[idx] == HASH_UNUSED) break;
// 		idx = mod_pow2(idx + 1, m.cap);
// 	}
// }
// template<typename T> void map_clear(DMap<T>& m) {
// 	m.count = 0;
// 	mem_zero_array(m.hashes, m.cap);
// }

// template<typename T, typename Cmp> void sort_insert(Slice<T> slice, Cmp cmp) {
// 	for(i32 i = 1; i < slice.count; i++) {
// 		T key = slice[i];
// 		i32 j = i - 1;
// 		while(j >= 0 && cmp(key, slice[j])) {
// 			slice[j + 1] = slice[j];
// 			j--;
// 		}
// 		slice[j + 1] = key;
// 	}
// }

// template<typename T, typename Cmp> i32 _lomuto_partition(T* arr, i32 low, i32 high, Cmp cmp) {
// 	T pivot = arr[high];
// 	i32 i = low;
// 	for(i32 j = low; j < high; j++) {
// 		if(cmp(arr[j], pivot)) {
// 			swap(arr[i], arr[j]);
// 			i++;
// 		}
// 	}
// 	swap(arr[i], arr[high]);
// 	return i;
// }
// template<typename T, typename Cmp> void _quick_sort(Slice<T> arr, i32 low, i32 high, Cmp cmp) {
// 	if(low < high) {
// 		i32 p = _lomuto_partition(arr.data, low, high, cmp);
// 		_quick_sort(arr, low, p - 1, cmp);
// 		_quick_sort(arr, p + 1, high, cmp);
// 	}
// }
// template<typename T, typename Cmp> void sort_quick(Slice<T> arr, Cmp cmp) { _quick_sort(arr, 0, arr.count-1, cmp); }

template<typename T, typename Cmp> void _merge(T* arr, T* tmp, u32 left, u32 mid, u32 right, Cmp cmp) {
	u32 i = left;
	u32 j = mid + 1;
	u32 k = left;
	while(i <= mid && j <= right) {
		if(!cmp(arr[j], arr[i])) {
			tmp[k++] = arr[i++];
		} else {
			tmp[k++] = arr[j++];
		}
	}
	while(i <= mid) {
		tmp[k++] = arr[i++];
	}
	while(j <= right) {
		tmp[k++] = arr[j++];
	}
	for(u32 x = left; x <= right; ++x) {
		arr[x] = tmp[x];
	}
}
template<typename T, typename Cmp> void _merge_sort(T* arr, T* tmp, u32 left, u32 right, Cmp cmp) {
	if(left >= right) return;
	u32 mid = left + (right - left) / 2;
	_merge_sort(arr, tmp, left, mid, cmp);
	_merge_sort(arr, tmp, mid + 1, right, cmp);
	_merge(arr, tmp, left, mid, right, cmp);
}
template<typename T, typename Cmp> void sort_merge(Allocator alloc, Slice<T> arr, Cmp cmp) {
	if(arr.count < 2) return;
	Slice tmp = push_slice(alloc, T, arr.count);
	_merge_sort(arr.data, tmp.data, 0, arr.count-1, cmp);
}

///////////////////////////////////
// Radix
u32 sort_u32_from_i32(i32 x);
u32 sort_u32_from_f32(f32 sort_key);

struct SortEntry32 {
	u32 key;
	u32 idx;
};
struct SortEntry64 {
	u64 key;
	u64 idx;
};
void sort_radix32(Slice<SortEntry32> arr);
void sort_radix64(Slice<SortEntry64> arr);

////////////////////////////////////////////////////////////////////////
// @OS core
typedef u32 FilePropertyFlags;
enum {
	FilePropertyFlag_IsFolder = 1<<0,
};

struct FileProperties {
	u64 size;
	u64 modified;
	u64 created;
	FilePropertyFlags flags;
};

typedef u32 OS_FileIterFlags;
enum {
	OS_FileIterFlag_SkipFolders     = 1<<0,
	OS_FileIterFlag_SkipFiles       = 1<<1,
};

struct OS_FileIter {
	OS_FileIterFlags flags;
	u8 memory[800];
};

struct OS_FileInfo {
	String name;
	FileProperties props;
};

typedef u32 OS_AccessFlags;
enum {
	OS_AccessFlag_Read       = 1<<0,
	OS_AccessFlag_Write      = 1<<1,
	OS_AccessFlag_Trunc      = 1<<2,
	OS_AccessFlag_Execute    = 1<<3,
	OS_AccessFlag_Append     = 1<<4,
	OS_AccessFlag_ShareRead  = 1<<5,
	OS_AccessFlag_ShareWrite = 1<<6,
};

typedef u32 OS_WatchFlags;
enum {
	OS_WatchFlag_Create = 1<<0,
	OS_WatchFlag_Delete = 1<<1,
	OS_WatchFlag_Modify = 1<<2,
};

struct OS_Watch{
	OS_Handle handle;
	OS_WatchFlags flags;
};

typedef void ThreadEntryPointFn(void* p);
struct Thread { u64 v; };
// struct Mutex { u64 v; };
struct RWMutex { u64 v; };
// struct CondVar { u64 v; };
struct Barrier { u64 v; };

struct _MutexScope {
	Mutex& mutex;
	_MutexScope(Mutex& mutex_);
	~_MutexScope();
};
#define MutexScope(m) DeferLoop(os_mutex_lock(m), os_mutex_unlock(m))
#define MutexScope2(m) _MutexScope Glue(_lock_scope, __LINE__)(m)

String os_cur_filepath();
String os_cur_directory();
String os_cur_binary_name();
u64 os_commited_size();
u64 os_reserved_size();
Slice<String> os_args();

void os_init(Slice<char*> args);
void os_exit(i32 exit_code);

u64 os_now_ns();
void os_sleep_ms(u64 ms);
void os_sleep_us(u64 us);
void os_console_write(String message, u32 color);
String os_get_environment(String name);

///////////////////////////////////
// Memory
u8*  os_reserve(u64 size);
b32  os_commit(void* ptr, u64 size);
void os_decommit(void* ptr, u64 size);
void os_release(void* ptr, u64 size);

//////////////////////////////////////////////////////////////////////////
// Files
OS_Handle      os_file_open(String path, OS_AccessFlags flags);
void           os_file_close(OS_Handle file);
u64            os_file_read(OS_Handle file, Slice<u8> out_data);
u64            os_file_write(OS_Handle file, Slice<u8> data);
u64            os_file_size(OS_Handle file);
FileProperties os_file_properties(OS_Handle file);
Slice<u8>      os_file_path_read_all(Allocator arena, String path);
String         os_file_path_read_all_str(Allocator arena, String path);
u64            os_file_path_write_all(String path, Slice<u8> data);
b32            os_file_path_exists(String path);
b32            os_file_path_copy(String src, String dst);
void           os_file_path_copy_mtime(String src, String dst);
FileProperties os_file_path_properties(String path);
u64      						os_file_path_mtime(String path);
void           os_file_path_rename(String path, String new_name);
void           os_file_path_remove(String path);
void           os_file_path_move(String src, String dst);

///////////////////////////////////
// Directory
OS_Handle os_directory_open(String path);
OS_Handle os_directory_make(String path);
b32       os_directory_path_exist(String path);

///////////////////////////////////
// Watch
OS_Watch      os_watch_open(OS_WatchFlags flags);
void          os_watch_close(OS_Watch watch);
OS_Handle     os_watch_attach(OS_Watch watch, String name);
void          os_watch_deattach(OS_Watch watch, OS_Handle attached);
Slice<String> os_watch_check(Allocator arena, OS_Watch watch);

///////////////////////////////////
// Directory iteration
OS_FileIter*       os_file_iter_begin(Allocator arena, String path, OS_FileIterFlags flags);
b32                os_file_iter_next(Allocator arena, OS_FileIter* iter, OS_FileInfo* info_out);
void               os_file_iter_end(OS_FileIter* iter);
Slice<OS_FileInfo> os_file_iter_directory(Allocator arena, String path, OS_FileIterFlags flags);

///////////////////////////////////
// Processes
OS_Handle os_process_make(Slice<String> arr);
i32       os_process_join(OS_Handle handle);

///////////////////////////////////
// Threads
Thread os_thread_make(ThreadEntryPointFn* func, void* ptr);
b32 os_thread_join(Thread handle);
void os_thread_detach(Thread handle);

///////////////////////////////////
// Sync primitives
void os_futex_wait(Futex* futex, u32 expect_val);
void os_futex_wake(Futex* futex, u32 num_waiters);

void os_mutex_lock(Mutex& mutex);
b32  os_mutex_try_lock(Mutex& mutex); // returns 1 on success
void os_mutex_unlock(Mutex& mutex);

void os_cond_wait(CondVar& cv, Mutex& mutex);
void os_cond_wake_one(CondVar& cv);
void os_cond_wake_all(CondVar& cv);

void os_sem_wait(Semaphore& s);
b32 os_sem_try_wait(Semaphore& s);
void os_sem_post(Semaphore& s);

////////////////////////////////////////////////////////////////////////
// Lib
OS_Handle os_lib_open(String path);
void      os_lib_close(OS_Handle lib);
void*     os_lib_get_proc(OS_Handle lib, String name);

template<typename T> struct VArray {
	u32 count;
	u64 cap;
	T* data;
	T& operator[](u32 idx) { Assert(idx < count); return data[idx]; }
	T* begin() { return data; }
	T* end() { return data + count; }
};

template<typename T> void array_grow(VArray<T>& a, u32 min_cap) {
	if(min_cap <= a.cap) return;
	if(a.data) {
		u64 old_pos = align_up(a.cap*sizeof(T), OS_PAGE_SIZE);
		u64 pos = align_up((a.cap + min_cap)*sizeof(T), OS_PAGE_SIZE);
		os_commit((u8*)a.data + old_pos, pos - old_pos);
		a.cap = pos / sizeof(T);
	} else {
		a.data = (T*)os_reserve(64*MB);
		u64 cmt = align_up(min_cap * sizeof(T), OS_PAGE_SIZE);
		os_commit(a.data, cmt);
		a.cap = cmt / sizeof(T);
	}
}
template<typename T> u32 array_push(VArray<T>& a, T e) {
	array_grow(a, a.count + 1);
	a.data[a.count] = e;
	return a.count++;
}
template<typename T> u32 array_push_empty(VArray<T>& a, T e) {
	array_grow(a, a.count + 1);
	return a.count++;
}
template<typename T> void array_push_elems(VArray<T>& a, Slice<T> elems) {
	array_grow(a, a.count + elems.count);
	mem_copy_array(a.data + a.count, elems.data, elems.count);
	a.count += elems.count;
}
template<typename T> void array_swap_remove(VArray<T>& a, u32 idx) {
	Assert(idx < a.count);
	a.data[idx] = a.data[--a.count];
}
template<typename T> void array_clear(VArray<T>& a) { a.count = 0; }
template<typename T> T array_pop(VArray<T>& a)  { Assert(a.count); return a.data[--a.count]; }
template<typename T> T array_back(VArray<T>& a) { Assert(a.count); return a.data[a.count-1]; }

////////////////////////////////////////////////////////////////////////
// @OS Gfx
enum Key {
	// Control keys
	Key_None,
	Key_Backspace = 1,
	Key_Enter,
	Key_Tab,
	Key_Delete,
	Key_LShift,
	Key_Shift = Key_LShift,
	Key_RShift,
	Key_LCtrl,
	Key_Ctrl = Key_LCtrl,
	Key_RControl,
	Key_LAlt,
	Key_Alt = Key_LAlt,
	Key_RAlt,
	Key_Escape,
	Key_Capslock,
	Key_Super,

	// Navigation
	Key_Space,
	Key_Pageup,
	Key_Pagedown,
	Key_End,
	Key_Home,
	Key_Left,
	Key_Up,
	Key_Right,
	Key_Down,

	// Special keys
	Key_Pause,
	Key_Print,
	Key_Printscreen,
	Key_Lsuper,
	Key_Rsuper,
	Key_Apps,
	Key_Numlock,

	// Numbers
	Key_0,
	Key_1,
	Key_2,
	Key_3,
	Key_4,
	Key_5,
	Key_6,
	Key_7,
	Key_8,
	Key_9,

	// Letters
	Key_A,
	Key_B,
	Key_C,
	Key_D,
	Key_E,
	Key_F,
	Key_G,
	Key_H,
	Key_I,
	Key_J,
	Key_K,
	Key_L,
	Key_M,
	Key_N,
	Key_O,
	Key_P,
	Key_Q,
	Key_R,
	Key_S,
	Key_T,
	Key_U,
	Key_V,
	Key_W,
	Key_X,
	Key_Y,
	Key_Z,

	// Function keys
	Key_F1,
	Key_F2,
	Key_F3,
	Key_F4,
	Key_F5,
	Key_F6,
	Key_F7,
	Key_F8,
	Key_F9,
	Key_F10,
	Key_F11,
	Key_F12,

	// Symbols
	Key_Semicolon,
	Key_Apostrophe,
	Key_Quote = Key_Apostrophe,
	Key_Comma,
	Key_Dot,
	Key_Equal,
	Key_Minus,
	Key_Grave,
	Key_LBracket,
	Key_RBracket,
	Key_Slash,
	Key_Backslash,

	Key_COUNT
};

enum MouseButton {
	MouseButton_Left,
	MouseButton_Right,
	MouseButton_Middle,
	MouseButton_COUNT,
};

typedef u32 OS_Modifiers;
enum {
	OS_Modifier_Ctrl  = 1<<0,
	OS_Modifier_Shift = 1<<1,
	OS_Modifier_Alt   = 1<<2,
};

enum OS_EventKind {
	OS_EventType_Key,
	OS_EventType_MouseButton,
	OS_EventType_MouseMove,
	OS_EventType_Wheel,
	OS_EventType_Modifier,
	OS_EventType_Text,
};

struct OS_InputEvent {
	OS_EventKind type;
	Key key;
	MouseButton mouse_button;
	u32 character;
	b32 is_pressed;
	OS_Modifiers modifier;
	f32 x, y;
	u32 codepoint;
};

u8 os_key_to_character(Key key, OS_Modifiers modifiers);

void os_gfx_init();

////////////////////////////////////////////////////////////////////////
// Window related
void   os_pump_messages();
b32    os_window_should_close();
void   os_window_close();
V2u    os_win_size();
u32    os_win_width();
u32    os_win_height();
V2u    os_screen_size();
u32    os_screen_width();
u32    os_screen_height();
void   os_get_gfx_handlers(void* out);
void   os_clipboard_text_set(String str);
String os_clipboard_text_get();

////////////////////////////////////////////////////////////////////////
// Cursor
void os_cursor_show();
void os_cursor_hide();
b32  os_cursor_is_hiden();
void os_cursor_confine_window();
void os_cursor_release_window();
void os_cursor_lock();
void os_cursor_unlock();
void os_mouse_set_pos(V2i pos); // works only when cursor is hidden

////////////////////////////////////////////////////////////////////////
// Input
Slice<OS_InputEvent> os_get_input_events();
u64* os_get_keys();
OS_Modifiers os_key_modifiers();
f32 os_key_repeat_delay();
f32 os_key_repeat_interval();

b32 os_key_down(Key key);
b32 os_key_up(Key key);
b32 os_key_was_down(Key key);
b32 os_key_was_up(Key key);
b32 os_key_pressed(Key key);
b32 os_key_released(Key key);

b32 os_mouse_is_button_down(MouseButton button);
b32 os_mouse_is_button_up(MouseButton button);
b32 os_mouse_was_button_down(MouseButton button);
b32 os_mouse_was_button_up(MouseButton button);
b32 os_mouse_is_button_pressed(MouseButton button);
b32 os_mouse_is_button_released(MouseButton button);
V2  os_mouse_pos();
V2  os_mouse_wheel();
f32 os_mouse_wheel_horizontal();
V2  os_mouse_dt();

const char* imgui_platform_get_clipboard_text(struct ImGuiContext* ctx);
void imgui_platform_set_clipboard_text(struct ImGuiContext* ctx, const char* text);

////////////////////////////////////////////////////////////////////////
// @Thread

#define THREAD_MAX_TASKS     1024
#define THREAD_WORKER_COUNT  4
#define THREAD_TASK_CTX_SIZE 128

enum TaskPriority {TaskPriority_High, TaskPriority_Low, TaskPriority_COUNT};

typedef void TaskFn(void* ctx);
typedef void (*ParallelForFn)(void* ctx, u32 base, u32 count);

struct WaitGroup {
	Futex pending;
	b32   has_waiter;
};

struct Task {
	void (*fn)(void* data);
	WaitGroup* wg;
	u8 data[THREAD_TASK_CTX_SIZE];
};

template<typename F> struct TaskDesc {
	WaitGroup* wg;
	TaskPriority prio;
	F f;
};

struct ThreadPool {
	Thread threads[THREAD_WORKER_COUNT];
	QueueMPMC<Task, THREAD_MAX_TASKS> queues[TaskPriority_COUNT];
	Futex     wake_seq;
	u32       sleepers;
	WaitGroup all;
};

void thread_submit(WaitGroup* wg, Task t, TaskPriority prio);
template<typename F> void thread_push(WaitGroup* wg, TaskPriority prio, F f) {
	static_assert(sizeof(F) <= THREAD_TASK_CTX_SIZE);
	static_assert(alignof(F) <= alignof(void*));
	Task t = {};
	t.fn = [](void* d) { (*(F*)d)(); };
	mem_copy(t.data, &f, sizeof(F));
	thread_submit(wg, t, prio);
}
void thread_push(WaitGroup* wg, TaskPriority prio, void* ctx, TaskFn* fn);
void thread_wait(WaitGroup* wg);
void thread_wait_all();
void thread_parallel_for(u32 count, u32 chunk, void* ctx, ParallelForFn fn, TaskPriority prio = TaskPriority_High);
void thread_pool_init();

////////////////////////////////////////////////////////////////////////
// @Profile
#define PROF_HISTORY_COUNT 60
#define PROF_EVENT_COUNT 4096
enum {
	Prof_TrackGpu,
	Prof_TrackMainThread,
	Prof_TrackWorkers,
};

struct ProfEvent {
	u32 depth : 8;
	u32 col : 24;
	String name;
	u64 start_tsc;
	u64 end_tsc;
};

struct ProfTrack {
	Queue<ProfEvent, PROF_EVENT_COUNT> events;
	u32 cur_write;
	Array<Rng1u, PROF_HISTORY_COUNT> events_ranges;
};

struct ProfState {
	u32 main_stack_depth;
	Array<u32, 32> main_stack_idx;
	ProfTrack tracks[Prof_TrackWorkers + THREAD_WORKER_COUNT];
	Array<Rng1u64, PROF_HISTORY_COUNT> frames_tsc;
	Array<ProfEvent, 32> workers_stack[THREAD_WORKER_COUNT];
	Mutex workers_lock[THREAD_WORKER_COUNT];
	u64 tsc_start;
	b32 paused;
	b32 pause_toggle;
	u32 cur_frame;
};

void prof_begin_block(String label);
void prof_end_block();
void prof_begin_frame();
void prof_end_frame();

struct _ProfScope {
	_ProfScope(String label) { prof_begin_block(label); }
	~_ProfScope() { prof_end_block(); }
};

#if BUILD_DEV
	#define ProfBeginBlock(str) prof_begin_block(str)
	#define ProfEndBlock()      prof_end_block()
	#define ProfScope(str)      DeferLoop(prof_begin_block(str), prof_end_block())
	#define ProfScope2(Name, ...) _ProfScope Glue(__profiler_block, __LINE__)(Name, ##__VA_ARGS__)
	#define ProfFunc ProfScope2(__func__)
#else
	#define ProfBeginBlock(str)
	#define ProfEndBlock(str)
	#define ProfScope(str)
	#define ProfScope2(Name, ...)
	#define ProfFunc
#endif

forward_var f32 time_dt;
forward_var f32 time_now;
forward_var u32 current_frame;
forward_var u64 cpu_frequency;
forward_var ThreadPool thread_st;
forward_var ProfState prof_st;
forward_var thread_local TCTX tctx;




