#ifndef __CHHI__StringHelper_h_
#define __CHHI__StringHelper_h_
#define __CHHI__StringHelper_h_created_ 20250426
#define __CHHI__StringHelper_h_updated_ 20261210


#include <assert.h>
#include <string.h>

#include <CxxVerCheck.h>
#include <msvc_extras.h>
#include <ps_TCHAR.h>
#include <sdring.h>
#include <_MINMAX_.h>
#include <commdefs.h>


////////////////////////////////////////////////////////////////////////////
//-- namespace nonamespace { 
////////////////////////////////////////////////////////////////////////////
// Place API function declarations in this namespace.


int shp_stricmp(const TCHAR *s1, const TCHAR *s2);
// -- Case insensitive string comparison.
// Returns(retval):
// 0: s1 and s2 equal.
// Negative: concludes s1<s2
// Positive: concludes s1<s2
// `abs(retval)-1` tells the first difference offset.

Sdring SdringGetLower(const Sdring& ins);
Sdring SdringGetUpper(const Sdring& ins);


//////// StringSplitter template class ////////

inline bool StringSplitter_IsCrlf(int charval)
{
	return (charval == '\r' || charval == '\n') ? true : false;
}

inline bool StringSplitter_IsSpacechar(int charval)
{
	return (charval == ' ') ? true : false;
}

inline bool StringSplitter_IsSpaceTab(int charval)
{
	return (charval == ' ' || charval == '\t') ? true : false;
}

inline bool StringSplitter_TrimNone(int)
{
	return false;
}

template<
	typename TString, // can be char* or wchar_t*, or any type that supports operator[] 
	bool IsSplitterChar(int charval) = StringSplitter_IsCrlf,
	bool IsTrimChar(int charval) = StringSplitter_TrimNone,
	bool want_null_split = false
	>
	// Difference of splitter-char and trim-char: If trim-char appears inside a substring,
	// for example, a space-char inside " United States " will not be trimmed. 
	// So the produced substring is "United States".
	// Note: If a char is splitter-char, it should NOT also be a trim-char.
class StringSplitter
{
public:
	StringSplitter(const TString &s, int startpos=0, int scanlen=-1)
		: m_str(s), m_startpos(startpos)
	{
		if(scanlen>=0)
		{
			m_endpos_ = startpos + scanlen;
		}
		else 
		{	// m_endpos determined by NUL char
			m_endpos_ = startpos;
			while( m_str[m_endpos_] != '\0' )
				m_endpos_++;
		}

		reset();
	}

	void reset()
	{
		m_nowpos = m_startpos;
		m_next_done = false;
	}

	int next(int *p_nowlen=nullptr)
	{
		SETTLE_OUTPUT_PTR(int, p_nowlen, 0)

		// Return an offset value that points to the next sub-string.
		// *p_nowlen tells the length of this-return's sub-string.

		if (m_next_done)
			return -1;

// 		assert(!IsTrimChar(m_str[m_nowpos]));
// 		if(!want_null_split)
// 			assert(!IsSplitterChar(m_str[m_nowpos]));

		// We're at a substring start, now scan for word length.

		int word_at_pos = m_nowpos;

		for(;;)
		{
			if( IsEnd() || IsSplitterChar(m_str[m_nowpos]) )
			{
				// Meet substring end.
				// Scan backward and drop those trailing trim-chars.

				int tailpos_ = m_nowpos;

				if(tailpos_ > word_at_pos)
				{
					while (IsTrimChar(m_str[tailpos_ - 1]))
						tailpos_--;
				}

				*p_nowlen = tailpos_ - word_at_pos;

				// Hint: We do early rescan for next substring, so that user can have the freedom
				// to NUL-terminate the current substring @word_at_pos+nowlen .

				if (IsEnd())
				{
					m_next_done = true;

					if(!want_null_split && *p_nowlen==0)
						return -1;
				}
				else
				{
					m_nowpos++;
					SkipSpiltterTrimChars();
				}

				if(!want_null_split && *p_nowlen==0)
				{
					word_at_pos = m_nowpos;
					continue;
				}
				
				return word_at_pos;
			}
			else
			{
				m_nowpos++;
			}
		}
	}

	int count()
	{
		reset();
		int n = 0;
		while (next() != -1)
			n++;

		reset();
		return n;
	}

#ifdef CXX14_OR_NEWER
	decltype(auto) operator[](size_t index) {
		return m_str[index];
	}
	decltype(auto) operator[](size_t index) const {
		return m_str[index];
	}
#endif

private:
	bool IsEnd() { return m_nowpos == m_endpos_; }

	void SkipSpiltterTrimChars() // changes m_nowpos
	{
		for (;;)
		{
			if (IsEnd())
				return;

			if(want_null_split && IsSplitterChar(m_str[m_nowpos]))
				return;

			if (IsTrimChar(m_str[m_nowpos]) || IsSplitterChar(m_str[m_nowpos]))
				m_nowpos++;
			else
				return;
		}
	}

private:
	const TString &m_str;

	int m_startpos;
	int m_nowpos;
	int m_endpos_;

	bool m_next_done;
};

/* Example usage:

void test1()
{
	TCHAR *ws = _T("AB;xyz;;1234");
	StringSplitter<decltype(ws), IsSplitterChar> sp(ws);

	int i=0;
	for(;;i++)
	{
		int len = 0;
		int pos = sp.next(&len);
		if(pos==-1)
			break;

		_tprintf(_T("[#%d] %.*s\n"), i, len, &ws[pos]);
	}

	_tprintf(_T("\n"));

	wstring s2 = ws;
	StringSplitter<wstring, IsSplitterChar> sp2(s2, 0, s2.length());
	for(i=0;; i++)
	{
		int len = 0;
		int pos = sp2.next(&len);
		if(pos==-1)
			break;

		wstring sub = s2.substr(pos, len);
		wcout << L"{#" << i << L"} " << sub << endl;
	}
}

*/

//
// [2026-07-03] Dynamic-param flavor of StringSplitter
//

template<typename T_CHAR>
class IStringSplitter
{
private:
	virtual bool IsSplitterChar(T_CHAR charval) = 0;
	virtual bool IsTrimChar(T_CHAR charval) = 0;

public:
	virtual ~IStringSplitter() {}

	IStringSplitter(bool _want_null_split=false)
	{
		want_null_split = _want_null_split;
		m_str = nullptr;
		m_startpos = m_endpos_ = 0;
		reset();
	}

	void input(const T_CHAR *s, int startpos=0, int scanlen=-1)
	{
		m_str = s;
		m_startpos = startpos;

		if(s==nullptr && startpos==0)
			scanlen = 0; // force NULL input to be zero length

		if (scanlen >= 0)
		{
			m_endpos_ = startpos + scanlen;
		}
		else
		{	// m_endpos determined by NUL char
			m_endpos_ = startpos;
			while (m_str[m_endpos_] != '\0')
				m_endpos_++;
		}

		reset();
	}

	void reset()
	{
		m_nowpos = m_startpos;
		m_next_done = false;
	}

	int next(int *p_nowlen=nullptr)
	{
		SETTLE_OUTPUT_PTR(int, p_nowlen, 0)

		// Return an offset value that points to the next sub-string.
		// *p_nowlen tells the length of this-return's sub-string.

		if (m_next_done)
			return -1;

		// We're at a substring start, now scan for word length.

		int word_at_pos = m_nowpos;

		for(;;)
		{
			if( IsEnd() || IsSplitterChar(m_str[m_nowpos]) )
			{
				// Meet substring end.
				// Scan backward and drop those trailing trim-chars.

				int tailpos_ = m_nowpos;

				if(tailpos_ > word_at_pos)
				{
					while (IsTrimChar(m_str[tailpos_ - 1]))
						tailpos_--;
				}

				*p_nowlen = tailpos_ - word_at_pos;

				// Hint: We do early rescan for next substring, so that user can have the freedom
				// to NUL-terminate the current substring @word_at_pos+nowlen .

				if (IsEnd())
				{
					m_next_done = true;

					if(!want_null_split && *p_nowlen==0)
						return -1;
				}
				else
				{
					m_nowpos++;
					SkipSpiltterTrimChars();
				}

				if(!want_null_split && *p_nowlen==0)
				{
					word_at_pos = m_nowpos;
					continue;
				}
				
				return word_at_pos;
			}
			else
			{
				m_nowpos++;
			}
		}
	}

	int count()
	{
		reset();
		int n = 0;
		while (next() != -1)
			n++;

		reset();
		return n;
	}

#ifdef CXX14_OR_NEWER
	decltype(auto) operator[](size_t index) {
		return m_str[index];
	}
	decltype(auto) operator[](size_t index) const {
		return m_str[index];
	}
#endif

private:
	bool IsEnd() { return m_nowpos == m_endpos_; }

	void SkipSpiltterTrimChars() // changes m_nowpos
	{
		for (;;)
		{
			if (IsEnd())
				return;

			if (want_null_split && IsSplitterChar(m_str[m_nowpos]))
				return;

			if (IsTrimChar(m_str[m_nowpos]) || IsSplitterChar(m_str[m_nowpos]))
				m_nowpos++;
			else
				return;
		}
	}
private:
	const T_CHAR *m_str;
	bool want_null_split;

	int m_startpos;
	int m_nowpos;
	int m_endpos_;

	bool m_next_done;
};

template<typename T_CHAR>
class CStringSplitter : public IStringSplitter<T_CHAR>
	// this class depicts normal splitter traits
{
public:
	CStringSplitter(
		const T_CHAR arSplitterChars[], int nSplitterChars,
		const T_CHAR arTrimChars[], int nTrimChars,
		bool want_null_split=false) 
		: IStringSplitter<TCHAR>(want_null_split)
	{
		int i;
		mar_SplitterChars[0] = mar_TrimChars[0] = T_CHAR(0);

		m_nSplitterChars = _MIN_(nSplitterChars, MaxCheck);
		for(i=0; i<m_nSplitterChars; i++)
			mar_SplitterChars[i] = arSplitterChars[i];

		m_nTrimChars = _MIN_(nTrimChars, MaxCheck);
		for(i=0; i<m_nTrimChars; i++)
			mar_TrimChars[i] = arTrimChars[i];
	}

	bool IsSplitterChar(T_CHAR charval) cxx11_override
	{
		for(int i=0; i<m_nSplitterChars; i++)
		{
			if(charval == mar_SplitterChars[i])
				return true;
		}
		return false;
	}
	
	bool IsTrimChar(T_CHAR charval) cxx11_override
	{
		for(int i=0; i<m_nTrimChars; i++)
		{
			if(charval == mar_TrimChars[i])
				return true;
		}
		return false;
	}

private:
	enum { MaxCheck = 8 };
	T_CHAR mar_SplitterChars[MaxCheck];
	int m_nSplitterChars;
	T_CHAR mar_TrimChars[MaxCheck];
	int m_nTrimChars;
};



inline IStringSplitter<TCHAR>* tcsCreateStringSplitter(bool want_null_split,
	const TCHAR *inputs, int startpos=0, int scanlen=-1,
	const TCHAR* szSplitterChars=_T("\r\n"), const TCHAR* szTrimChars=_T(" \t"))
{
	int slen = (int)_tcslen(szSplitterChars);
	int tlen = (int)_tcslen(szTrimChars);

	IStringSplitter<TCHAR> *pss = new CStringSplitter<TCHAR>(
		szSplitterChars, slen,  szTrimChars, tlen,
		want_null_split);

	pss->input(inputs, startpos, scanlen);

	return pss; // Caller should `delete pss`
}


inline Sdrings SplitToSdrings(const TCHAR *szinput, 
	bool want_null_split=false,
	const TCHAR* szSplitterChars=_T("\r\n"), const TCHAR* szTrimChars=_T(" \t"))
{
	IStringSplitter<TCHAR> *pss = tcsCreateStringSplitter(want_null_split,
		szinput, 0, -1,
		szSplitterChars, szTrimChars);

	int parts = pss->count();
	Sdrings ss(parts);

	int i = 0;
	for(;; i++)
	{
		int len = 0;
		int pos = pss->next(&len);
		if(pos==-1)
			break;

		ss[i] = Sdring(szinput+pos, len);
	}

	assert(i==parts);
	delete pss;

	return ss;
}

inline Sdrings ZZSplitToSdrings(const TCHAR *zzinput)
{
	// This deals with WinAPI OPENFILENAME.lpstrFile's weird zzstr text buffer
	// when OFN_ALLOWMULTISELECT flag is enabled.
	// zzinput points multiple substrings separated by \0, and terminated by dual \0 .
	// Example:
	//		"D:\\somedir\0file1.txt\0file2.txt\0\0"

	if(!(zzinput && zzinput[0]))
		return Sdrings();

	// Count substrings sep by \0
	int scount = 0;
	const TCHAR *ptr = zzinput;

	for(;;)
	{
		scount++;
		int ilen = (int)_tcslen(ptr);

		if( ptr[ilen+1] == '\0' )
			break;

		ptr += ilen + 1;
	}

	Sdrings ssret(scount);

	ptr = zzinput;

	for (int i = 0; i < scount; i++)
	{
		int ilen = (int)_tcslen(ptr);

		ssret[i].setsn(ptr, ilen);

		ptr += ilen + 1;
	}

	return ssret;
}


inline Sdring MergeFromSdrings(const Sdrings& inss,
	const TCHAR* szJoinBy = _T("\r\n"), const TCHAR* szTrimChars = _T(" \t"))
{
	Sdring sret;
	int sscount = inss.count();

	for(int i=0; i<sscount; i++)
	{
		sret.append_self( inss[i].trim(szTrimChars, -1) );
		
		if(i<sscount-1)
			sret.append_self(szJoinBy, -1);
	}
	return sret;
}


Sdring& vlSdringAppendSelf(Sdring &s, const TCHAR *fmt, va_list args);

inline Sdring& vaSdringAppendSelf(Sdring &s, const TCHAR *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vlSdringAppendSelf(s, fmt, args);
	va_end(args);
	return s;
}

inline Sdring& vlSdringSet(Sdring &s, const TCHAR *fmt, va_list args)
{
	s.set_empty();
	vlSdringAppendSelf(s, fmt, args);
	return s;
}

inline Sdring& vaSdringSet(Sdring &s, const TCHAR *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vlSdringSet(s, fmt, args);
	va_end(args);
	return s;
}


Sdring SdringsJoin(const Sdring ars[], int scount,
	const TCHAR *arSep, int lenSep=-1, 
	int extra_tail=0);

inline Sdring SdringsJoin(const Sdrings& ssin, 
	const TCHAR *arSep, int lenSep=-1, int extra_tail=0)
{
	return SdringsJoin(ssin.get_array(), ssin.count(), arSep, lenSep, extra_tail);
}

inline Sdring StrJoin(const TCHAR* const arsz[], int scount, 
	const TCHAR *arSep, int lenSep=-1, int extra_tail=0)
{
	if(scount<=0)
		return nullptr;

	Sdrings ss(scount);
	for(int i=0; i<scount; i++)
		ss[i].setsz(arsz[i]);

	return SdringsJoin(ss, arSep, lenSep, extra_tail);
}


int SdringsFind(const Sdrings& ss, const TCHAR *needle, bool case_sensitive=true);
// -- Return found-index, -1 if not found.


bool StrEndsWith(const TCHAR *slong, const TCHAR *sshort, bool case_sensitive=true);


////////////////////////////////////////////////////////////////////////////
//-- } // namespace nonamespace
////////////////////////////////////////////////////////////////////////////


/*
////////////////////////////////////////////////////////////////////////////
 ___                 _                           _        _   _             
|_ _|_ __ ___  _ __ | | ___ _ __ ___   ___ _ __ | |_ __ _| |_(_) ___  _ __  
 | || '_ ` _ \| '_ \| |/ _ \ '_ ` _ \ / _ \ '_ \| __/ _` | __| |/ _ \| '_ \ 
 | || | | | | | |_) | |  __/ | | | | |  __/ | | | || (_| | |_| | (_) | | | |
|___|_| |_| |_| .__/|_|\___|_| |_| |_|\___|_| |_|\__\__,_|\__|_|\___/|_| |_|
              |_|                                                           
////////////////////////////////////////////////////////////////////////////
*/
// ++++++++++++++++++ Implementation Below ++++++++++++++++++


#if defined(StringHelper_IMPL) || (defined CHHI_ALL_IMPL && !defined CHHI_ALL_IMPL_HIDE_StringHelper) // [IMPL]


// >>> Include headers required by this lib's implementation

#include <assert.h>
#include <ctype.h> // shp_stricmp
//#include <commdefs.h> // for Uint, Uint64, enum bitwise-OR etc
#include <snTprintf.h>
#include <snTcat.h>
#include <_MINMAX_.h>

// <<< Include headers required by this lib's implementation




#define  vaDBG_MAX_LEVEL       StringHelper_DEBUG
#include <CHHI_vaDBG_enter.h>  // obscure some vaDBG functions


////////////////////////////////////////////////////////////////////////////
//-- namespace nonamespace {
////////////////////////////////////////////////////////////////////////////
// Place API function Implementation in this namespace.


int shp_stricmp(const TCHAR *s1, const TCHAR *s2)
{
	bool s1null = !s1 || !s1[0];
	bool s2null = !s2 || !s2[0];
	
	if(s1null && s2null)
		return true;
	if(s1null || s2null)
		return false;
		
	for(int i=0; s1[i] || s2[i]; i++)
	{
		if(toupper(s1[i]) < toupper(s2[i]))
			return -(i+1);
		else if(toupper(s1[i]) > toupper(s2[i]))
			return i+1;
	}
	
	return 0;
}

Sdring SdringGetLower(const Sdring& ins)
{
	int slen = ins.rawlen();
	Sdring sret(slen);
	if(slen>0)
	{
		int i;
		for(i=0; ins[i]; i++)
		{
			sret[i] = tolower(ins[i]);
		}
		assert(sret[i]=='\0'); //already NUL-term by Sdring's ctor
	}
	return sret;
}

Sdring SdringGetUpper(const Sdring& ins)
{
	int slen = ins.rawlen();
	Sdring sret(slen);
	if (slen > 0)
	{
		int i;
		for (i = 0; ins[i]; i++)
		{
			sret[i] = toupper(ins[i]);
		}
		assert(sret[i] == '\0'); //already NUL-term by Sdring's ctor
	}
	return sret;
}


Sdring& vlSdringAppendSelf(Sdring &s, const TCHAR *fmt, va_list args)
{
	const int oncelen_ = 1024;
	//	const int maxlen  = maxlen_ - 1;
	TCHAR sz[oncelen_] = _T("");
	int retlen = vsnTprintf(sz, oncelen_, fmt, args);
	if (retlen <= 0)
		return s; // no mem

	if (retlen < oncelen_)
	{
		s.append_self(sz, retlen);
		return s;
	}

	// Need to allocate a larger buffer.
	TCHAR *psz = new TCHAR[retlen + 1];
	int retlen2 = vsnTprintf(psz, retlen + 1, fmt, args);
	if (retlen2 > 0)
	{
		s.append_self(psz, retlen);
	}
	delete[] psz;
	return s;
}


Sdring SdringsJoin(const Sdring ars[], int scount, 
	const TCHAR *arSep, int lenSep,
	int extra_tail)
{
	// Note(1): User can input arSep[0]=='\0' and lenSep==1, so that the resulting
	// string is joined by '\0'. WinAPI OPENFILENAME.lpstrFilter needs such zzstr.
	// Remember to pass extra_tail=1, to leave room for extra '\0' at end .
	//
	// Note(2): SdringsJoin respects input string's rawlen, instead of ztlen.
	
	if(scount<=0)
		return nullptr;

	if(lenSep<0)
		lenSep = (int)_tcslen(arSep);

	int i, totlen = 0;

	// count total length (totlen not including extra_tail)
	for(i=0; i<scount; i++)
	{
		totlen += ars[i].rawlen();
	}
	
	if(scount>1)
		totlen += (scount-1)*lenSep;

	int totlen_ex = totlen + _MAX_(0, extra_tail);
	Sdring sret( totlen_ex );

	const int csize = sizeof(TCHAR);
	int nowlen = 0;

	for(i=0; i<scount; i++)
	{
		int ilen = ars[i].rawlen();

		memcpy(sret.getptr()+nowlen, ars[i].c_str(), csize*ilen);
		nowlen += ilen;
		
		if(i<scount-1 && lenSep>0)
		{
			memcpy(sret.getptr()+nowlen, arSep, csize*lenSep);
			nowlen += lenSep;
		}
	}

	assert(nowlen==totlen);
	sret[nowlen] = '\0';

	sret[totlen_ex] = '\0';

	return sret;
}

int SdringsFind(const Sdrings& ss, const TCHAR *needle, bool case_sensitive)
{
	for(int i=0; i<ss.count(); i++)
	{
		int cmpret = 0;
		if (case_sensitive)
			cmpret = _tcscmp(ss[i], needle);
		else
			cmpret = shp_stricmp(ss[i], needle);

		if(cmpret==0)
			return i;
	}

	return -1;
}


bool StrEndsWith(const TCHAR *slong, const TCHAR *sshort, bool case_sensitive)
{
	int len_long = (int)_tcslen(slong);
	int len_short = (int)_tcslen(sshort);
	int len_diff = len_long - len_short;
	
	if(len_long<len_short)
		return false;
	
	int cmpret = 0;
	if(case_sensitive)
		cmpret = _tcscmp(slong+len_diff, sshort);
	else
		cmpret = shp_stricmp(slong+len_diff, sshort);
	
	return cmpret==0 ? true : false;
}

////////////////////////////////////////////////////////////////////////////
//-- } // namespace nonamespace
////////////////////////////////////////////////////////////////////////////



#undef   vaDBG_MAX_LEVEL
#include <CHHI_vaDBG_leave.h>  // reinstate all vaDBG functions


#endif // [IMPL]


#endif // include once guard
