// call.h - calls through pointers (vtables, callbacks), portable and testable.
//
//   VFUNC(obj, 0x1C)                       the function pointer at byte offset 0x1C of obj's vtable
//   CallThis<int32_t>(fn, self, a, b)      __thiscall: self in ecx, the callee pops the rest
//   CallStd<void>(fn, a)                   __stdcall
//   CallC<float>(fn, a)                    __cdecl
//
// The automatic oracle (MH2_ORACLE) turns each call into an event it can compare with the
// original's: same target, same arguments.
#pragma once
#include "types.h"

#define VFUNC(obj, byteOffset) (*(void**)(*(uint8_t**)(obj) + (byteOffset)))

namespace mh2_call {
template <class T> struct Words { enum { n = (sizeof(T) + 3) / 4 }; };
template <class T> inline uint32_t* Put(uint32_t* w, T v)
{
    if (sizeof(T) < 4) {
        w[0] = 0;
    }
    __builtin_memcpy(w, &v, sizeof(T));
    return w + Words<T>::n;
}
inline uint32_t Sizes(int) { return 0; }
template <class T, class... A> inline uint32_t Sizes(int i, T, A... rest)
{
    // two bits per word: 1 = one byte, 2 = two bytes, 0 = whole word
    return ((sizeof(T) == 1 ? 1u : sizeof(T) == 2 ? 2u : 0u) << (2 * i)) | Sizes(i + (int)Words<T>::n, rest...);
}
template <class... A> struct Count;
template <> struct Count<> { enum { n = 0 }; };
template <class T, class... A> struct Count<T, A...> { enum { n = Words<T>::n + Count<A...>::n }; };
}  // namespace mh2_call

#ifdef MH2_ORACLE
extern "C" uint32_t oracle_icall(void* fn, uint32_t conv, uint32_t words, uint32_t sizes, const uint32_t* w);
extern "C" float oracle_icall_f(void* fn, uint32_t conv, uint32_t words, uint32_t sizes, const uint32_t* w);
extern "C" uint64_t oracle_icall_q(void* fn, uint32_t conv, uint32_t words, uint32_t sizes, const uint32_t* w);
namespace mh2_call {
template <class R> struct Do {
    static R Go(void* f, uint32_t c, uint32_t n, uint32_t s, const uint32_t* w) { return (R)oracle_icall(f, c, n, s, w); }
};
template <> struct Do<void> {
    static void Go(void* f, uint32_t c, uint32_t n, uint32_t s, const uint32_t* w) { oracle_icall(f, c, n, s, w); }
};
template <> struct Do<bool> {
    static bool Go(void* f, uint32_t c, uint32_t n, uint32_t s, const uint32_t* w) { return (uint8_t)oracle_icall(f, c, n, s, w) != 0; }
};
template <> struct Do<float> {
    static float Go(void* f, uint32_t c, uint32_t n, uint32_t s, const uint32_t* w) { return oracle_icall_f(f, c, n, s, w); }
};
template <> struct Do<uint64_t> {
    static uint64_t Go(void* f, uint32_t c, uint32_t n, uint32_t s, const uint32_t* w) { return oracle_icall_q(f, c, n, s, w); }
};
template <class R, class... A> inline R Any(uint32_t conv, void* fn, A... a)
{
    uint32_t w[Count<A...>::n + 1];
    uint32_t* p = w;
    int order[] = {0, ((p = Put(p, a)), 0)...};
    (void)order;
    return Do<R>::Go(fn, conv, Count<A...>::n, Sizes(0, a...), w);
}
}  // namespace mh2_call
template <class R, class S, class... A> inline R CallThis(void* fn, S* self, A... a) { return mh2_call::Any<R>(2, fn, (void*)self, a...); }
template <class R, class... A> inline R CallStd(void* fn, A... a) { return mh2_call::Any<R>(1, fn, a...); }
template <class R, class... A> inline R CallC(void* fn, A... a) { return mh2_call::Any<R>(0, fn, a...); }
#else
#if defined(__i386__) || defined(_M_IX86)
#define MH2_THISCALL __attribute__((thiscall))
#define MH2_STDCALL __attribute__((stdcall))
#else
#define MH2_THISCALL
#define MH2_STDCALL
#endif
template <class R, class S, class... A> inline R CallThis(void* fn, S* self, A... a) { return ((R(MH2_THISCALL*)(void*, A...))fn)((void*)self, a...); }
template <class R, class... A> inline R CallStd(void* fn, A... a) { return ((R(MH2_STDCALL*)(A...))fn)(a...); }
template <class R, class... A> inline R CallC(void* fn, A... a) { return ((R(*)(A...))fn)(a...); }
#endif
