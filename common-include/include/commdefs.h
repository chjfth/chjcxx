#ifndef __commdefs_h_
#define __commdefs_h_
#define __commdefs_h_created_ 20021128
#define __commdefs_h_updated_ 20261016

/**************************************************************************

	Header file to present some common defines.

	Created by Chj on 2002.11.28

**************************************************************************/

// #include <stddef.h>

#include <utility> // for std::remove_reference

#include "CxxVerCheck.h"


typedef signed char Schar;

typedef unsigned int Uint;
typedef unsigned char Uchar;
typedef unsigned char Uint8;
	/* How come two names for "unsigned char"? `Uchar' implies readable 
	characters, i.e. probably not including those control chars;
	while Uint8 implies a binary data ranging from 0~255.	*/
typedef unsigned long Ulong;
typedef unsigned short Ushort;

typedef unsigned __int64 Uint64;
	// for gcc, please add compiler flag -D__int64="long long" ,
	// or, include my "ps_TypeDecl.h" first.

typedef unsigned long WinErr_t;  // as Windows API error code

typedef int RE_CODE;
	// RE_CODE: result code, normally 0 as "no error" if using this type,
	//some value other than 0 means an error code.

#define PARAM_NO_USE_0 0

#define NULL_PTR 0
#define NULL_BUF 0
#define NULL_IN 0
#define NULL_OUT 0

#define BUFSIZE_0 0


// Get the offset-value of `Member' in struct `Struct'
#if defined REQUIRE_offsetof && !defined(offsetof)
# define offsetof(Struct, Member) ( (int)& ((Struct*)0) -> Member )
#endif
// Note: VC++6 & ARM SDT have defined this in STDDEF.H

# define SUCCESS_0 0 //for some lib-function return 0 on success
# define NOERROR_0 0
# define FAIL__1 (-1)

typedef int YorN;
#if !(defined YES) && !(defined NO)
	// I think nobody will let YES=0 and NO=1
# define YES 1
# define NO 0
#endif

#define Ptr2Uint(ptr) ((unsigned int)(uintptr_t)(ptr))
// -- to avoid 64bit compiler warning like; 
//    warning C4311: 'type cast': pointer truncation from 'HMENU' to 'unsigned int'

#define Ptr2Uint64(ptr) ((unsigned __int64)(uintptr_t)(ptr))
// -- Usage: When MSVC printf a 64bit pointer using %p, the output could be very lengthy
//    like '000000000014FBA0'. To workaround, we could instead use:
//    printf("<0x%llX>", Ptr2Uint64(ptr))


#define FREE_MALLOCED(p) \
	do{ if(p){free(p); p=0;} }while(0)


#define CALL_IF_PRESENT(pFunc, ParamList) do{ if(pFunc) pFunc ParamList; }while(0)
	// call the function pointed to by `pFunc' if `pFunc' is not NULL.

#define ROUND2POWER(n, x) ( (n) & ~((x)-1) ) //down-round
	// x must be 2's power, e.g.
	// ROUND2POWER(8, 4) = ROUND2POWER(9, 4) = ROUND2POWER(10, 4) = ROUND2POWER(11, 4) = 8
	// ROUND2POWER(12, 4) = 12 

#define ROUND2POWER_U(n, x) ( (n) &= ~((x)-1) ) // _U means update.

#define UPROUND2POWER(n, x) ( (n)+(x)-1 & ~((x)-1) )
	// x must be 2's power, e.g.
	// UPROUND2POWER(8, 4) = 8
	// UPROUND2POWER(9, 4) = UPROUND2POWER(10, 4) = UPROUND2POWER(11, 4) = UPROUND2POWER(12, 4) = 12 

#define UPROUND2POWER_U(n, x) ( (n) = UPROUND2POWER(n,x) ) // _U means update.


#define OCC_DIVIDE(n, x) ( ((n)+(x)-1) / (x) ) // occupation divide, seeking for a better name

#define DOWN_ROUND(n, x) ( (n) / (x) * (x) )
#define UP_ROUND(n, x) ( OCC_DIVIDE(n, x) * (x) )

#define DOWN_ROUND_U(n, x) ( (n) = DOWN_ROUND(n,x) )
#define UP_ROUND_U(n, x) ( (n) = UP_ROUND(n,x) )


#define __lb__ {
#define __rb__ }


#ifndef ARRAY_SIZE 
// Clone of Visual C++ ARRAYSIZE(), but with a different name to use it on Linux as well.
extern"C++"
template <typename TElement, int N>
char (*
    RtlpNumberOf_commdefs( TElement (& rparam)[N] )
)[N];
#define ARRAY_SIZE(arr)  ( sizeof(*RtlpNumberOf_commdefs(arr)) )
#endif

template<typename T>
inline T int_pow(T base, Uint power)
{
	T ret = 1;
	for(Uint i=0; i<power; i++)
		ret *= base;

	return ret;
}


#ifdef __cplusplus
// Using this simple template to define an overloaded bitwise-or operator, so that
// bitwise-or of two or more enum values will result in the same enum type.
// Without this function, the result was an int.
// NOTE: ENUM_ENABLE_BITWISE_OR should normally be used in global scope, not in a class definition.
template<typename enum_type>
#if _MSC_VER >= 1900
constexpr // VC2015+ requires this
#endif
inline enum_type operator | (enum_type a, enum_type b) 
{
	return enum_type((int)a | b); 
}
//
template<typename enum_type>
#if _MSC_VER >= 1900
constexpr // VC2015+ requires this
#endif
inline enum_type operator & (enum_type a, enum_type b) 
{
	// Note: We still need to make an explicit conversion of second operand, like this:
	// 	ShowTs_et tsflags2 = tsflags & (ShowTs_et)~TsMillisec;
	
	return enum_type((int)a & b); 
}
#endif // #ifdef __cplusplus

// [2025-02-xx]

#define cox_MAKE_STRING(s) #s
#define coy_MAKE_STRING(s) cox_MAKE_STRING(s)

#define cox_MAKE_LSTRING(s) L ## #s
#define coy_MAKE_LSTRING(s) cox_MAKE_LSTRING(s)


// [2025-05-14]
#define SETTLE_OUTPUT_PTR(OutputDataType, outptr, default_val) \
	OutputDataType outptr##_to_localvar; \
	if(!outptr) \
		outptr = &outptr##_to_localvar; \
	*outptr = default_val; 
// -- Example: 
//	void foo(int* pout=nullptr)
//	{
//		SETTLE_OUTPUT_PTR(int, pout, 0) // Let *pout default to 0.
//		...
//	}
// Suggestion: Use newer DEFAULT_PTR_OUTPUT() instead

#ifdef CXX14_OR_NEWER
// [2026-05-04]
#define DEFAULT_PTR_OUTPUT(outptr, default_val) \
	std::remove_reference_t<decltype(*outptr)> outptr##_to_localvar; \
	if(!outptr) \
		outptr = &outptr##_to_localvar; \
	*outptr = default_val; 
// -- Example: 
//	void foo(bool* pout=nullptr)
//	{
//		DEFAULT_PTR_OUTPUT(pout, true) // Let *pout default to true.
//		...
//	}
#endif


// [2026-04-09] 

template<typename T>
T Bitfields_TurnOn(T& num, T bits_to_turn_on)
{
	num = static_cast<T>(num | bits_to_turn_on);
	return num;
}
template<typename T>
T Bitfields_TurnOff(T& num, T bits_to_turn_off)
{
	num = static_cast<T>(num & ~bits_to_turn_off);
	return num;
}
template<typename T>
bool Bitfields_IsAllBitsOn(T num, T bits_to_test)
{
	return (num & bits_to_test)==bits_to_test ? true : false;
}
template<typename T>
bool Bitfields_IsBitOn(T num, T bit_to_test)
{
	return Bitfields_IsAllBitsOn(num, bit_to_test);
}
template<typename T>
bool Bitfields_IsAllBitsOff(T num, T bits_to_test)
{
	return (num & ~bits_to_test)==0 ? true : false;
}
template<typename T>
bool Bitfields_IsBitOff(T num, T bit_to_test)
{
	return Bitfields_IsAllBitsOff(num, bit_to_test);
}


// [2026-06-30] 
#define memset_0_struct(stobj)  memset(&(stobj), 0, sizeof(stobj))


// [2026-07-13]
inline int RangeOffset_pon(int start, int end_, int offset)
{
	// From AmHotkey.ahk NewCoordFromHint()
	// PoN: offset can be Positive or Negative. If negative, it is counted from end_.

	if(offset>=0)
		return start + offset;
	else
		return end_ + offset;
}


#endif
