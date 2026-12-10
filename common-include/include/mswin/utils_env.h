#ifndef __CHHI__utils_env_h_ 
#define __CHHI__utils_env_h_
#define __CHHI__utils_env_h_created_ 20250830
#define __CHHI__utils_env_h_updated_ 20261210

#include <windows.h>
#include <windowsx.h>
#include <tchar.h>
#include <Sdring.h>


unsigned __int64 get_qpf();
unsigned __int64 get_qpc();

DWORD TrueGetMillisec();

inline const TCHAR *str_ANSIorUnicode()
{
	return sizeof(TCHAR)==1 ? _T("ANSI") : _T("Unicode");
}

BOOL Is_UserAnAdmin();

const TCHAR* GetExeFilename();
const TCHAR *GetExeStemname(); // the exe filename without .exe suffix
const TCHAR* GetExeDir();
bool SwitchToExeDir();

Sdring GetFullpathRelaToExe(const TCHAR *relapath);


const TCHAR* env_GetCpuArch();

TCHAR *parse_cmdparam_HEXRR(
	const TCHAR *T_cmdline, TCHAR outbuf[], int outbuflen, 
	int *p_retlen=nullptr, // optional
	bool *p_prefer_hexinput=nullptr // optional
	); // // return just outbuf.
	// note: was named parse_cmdparam_TCHARs() from G:\gitw\bookcode-mswin\share\vaDbg.cpp

#ifndef WIN32_LEAN_AND_MEAN // would obscure IUnknown definition
inline int com_GetRefCount(IUnknown *piu)
{
	if(!piu)
		return 0;

	piu->AddRef();
	return piu->Release();
}
#endif

typedef int int_Minute;
int_Minute util_GetTimeZoneOffset(void);
	//!< Query local time zone.
	/*!< Return time difference(in minutes) of local time to UTC.
	 Example, for time zone of China(UTC+8), this function returns 480 .
	 On a system not supporting timezone, it should return 0.
	 On a system supporting timezone but it fails, it should return -1.
	*/

int util_SimpleSysDpiScale(int input_pixels);


// [2026-07-08] The following 3 funcs enables using a modal dlgbox in modeless style.

UINT util_RegisterEndDialogMessage();
// -- RegisterMessage("Mark_EndDialog-20260708"), return the msgval.
//    Optional, informational purpose, always return the same value across multiple calls.

bool util_PostEndDialogMessage(HWND hdlgbox);
// -- When dlgbox implementer calls EndDialog(), call this function as well, 
//    to mark its dead state.

bool util_IsEndDialog(HWND hdlgbox);
// -- In dlgbox user's WinMain's message loop, when GetMessage() returns the 
//    "Mark_EndDialog-20260708" message, call this to check whether MSG.hwnd 
//     matches some hdlgbox, If so, go on DestroyWindow(hdlgbox); .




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
//
#if defined(utils_env_IMPL) || (defined CHHI_ALL_IMPL && !defined CHHI_ALL_IMPL_HIDE_utils_env) // [IMPL] begin
// [IMPL] //
// [IMPL] //
// Include system/OS headers here
#include <Shlwapi.h> // for StrRChr
#pragma comment(lib, "Shlwapi.lib")
#include <ospath.h>
// [IMPL] //
// [IMPL] //


unsigned __int64 get_qpf()
{
	LARGE_INTEGER li = {};
	BOOL succ = QueryPerformanceFrequency(&li);
	if(!succ)
		return (unsigned __int64)(__int64)-1;
	else
		return li.QuadPart;
}

unsigned __int64 get_qpc()
{
	LARGE_INTEGER li = {};
	BOOL succ = QueryPerformanceCounter(&li);
	if(!succ)
		return (unsigned __int64)(__int64)-1;
	else
		return li.QuadPart;
}

DWORD TrueGetMillisec()
{
	static __int64 s_qpf = get_qpf();

	// We should use QueryPerformanceCounter(), 
	// bcz GetTickCount only has 15.6 ms resolution.
	DWORD millisec = DWORD(get_qpc()*1000 / s_qpf);
	return millisec;
}


//#pragma comment(lib, "Shell32.lib")

#include <ShlObj.h>

BOOL Is_UserAnAdmin()
{
	// Define this wrapper instead of using IsUserAnAdmin(), bcz on VC2015 blames warning on a buggy line from ShlObj.h:
	/*
1>C:\Program Files (x86)\Microsoft SDKs\Windows\v7.1A\include\ShlObj.h(1151): warning C4091: 'typedef ': ignored on left of 'tagGPFIDL_FLAGS' when no variable is declared
1>         utils.cpp

The buggy line is(L#1146):

typedef enum tagGPFIDL_FLAGS
{
	GPFIDL_DEFAULT    = 0x0000,      // normal Win32 file name, servers and drive roots included
	GPFIDL_ALTNAME    = 0x0001,      // short file name
	GPFIDL_UNCPRINTER = 0x0002,      // include UNC printer names too (non file system item)
};

WinSDK 8.1 has fixed it.
	*/
	
	return IsUserAnAdmin();
}


const TCHAR* GetExeFilename()
{
	static TCHAR exepath[MAX_PATH] = _T("");
	static const TCHAR* s_pfilename = NULL;

	if(s_pfilename)
		return s_pfilename;

	GetModuleFileName(NULL, exepath, ARRAYSIZE(exepath));

	const TCHAR *pfilename = StrRChr(exepath, NULL, _T('\\'));
	if(pfilename && pfilename[1])
		return (s_pfilename = pfilename+1);
	else
		return _T("Unknown exepath"); // not likely
}


const TCHAR* GetExeStemname() // the exe filename without .exe suffix
{
	static TCHAR s_exestem[MAX_PATH] = _T("");

	if(s_exestem[0])
		return s_exestem;

	_tcscpy_s(s_exestem, GetExeFilename());

	int slen = (int)_tcslen(s_exestem);
	if( slen>4 && _tcsicmp(s_exestem+slen-4, _T(".exe"))==0 )
		s_exestem[slen-4] = '\0';
	else
	{ 
		// This executable name does not end with ".exe', so leave it alone.
	}
	return s_exestem;
}

const TCHAR* GetExeDir()
{
	static TCHAR exepath[MAX_PATH] = _T("");
	static const TCHAR* s_pdir = NULL;

	if(s_pdir)
		return s_pdir;

	GetModuleFileName(NULL, exepath, ARRAYSIZE(exepath));

	TCHAR *pLastSlash = StrRChr(exepath, NULL, _T('\\'));
	if (pLastSlash)
	{
		*pLastSlash = '\0';
		s_pdir = exepath;
		return exepath;
	}
	else
		return _T("");
}

bool SwitchToExeDir()
{
	const TCHAR *exedir = GetExeDir();
	BOOL succ = SetCurrentDirectory(exedir);
	return succ ? true : false;
}

Sdring GetFullpathRelaToExe(const TCHAR *relapath)
{
	// Special: if relapath is already a fullpath, return it as is.

	Sdring fullpath = ospath::paths_join2(GetExeDir(), relapath);
	return fullpath;
}

const TCHAR* env_GetCpuArch()
{
#if defined(_M_IX86)
	return _T("x86");
#elif defined(_M_X64)
	return _T("x64");
#elif defined(_M_ARM)
	return _T("ARM32");
#elif defined(_M_ARM64)
	return _T("ARM64");
#else
	return _T("CpuArch_Unknown");
#endif
}


#include <ShellAPI.h> // CommandLineToArgvW

TCHAR *parse_cmdparam_HEXRR(
	const TCHAR *T_cmdline, TCHAR outbuf[], int outbuflen, 
	int *p_retlen, bool *p_prefer_hexinput)
{
/*  T_cmdline should points to string from GetCommandLineA()/GetCommandLineW().

	If TCHAR is char (ANSI version), outbuf[] will be a char array.
	If TCHAR is WCHAR (Unicode version), outbuf[] will be a WCHAR array.

	Actual output TCHAR count will be returned in *p_retlen.

	If user passes more than one parameter, like this:

		EXENAME 41 42 7535 43 44

	Then each parameter will be considered a TCHAR in HEXRR representation, 
	and user gets 5 TCHARs on return.

	So in ANSI version, user will get sth. equivalent to:

		const char *outbuf = "\x41\x42\x35\x43\x44";

	In Unicode version, user will get sth. equivalent to:
		
		const WCHAR *outbuf = "\x0041\x0042\x7535\x0043\x0044";

	If only one parameter is given, like this:

		EXENAME "AB cde"

	The string of "AB cde" (6 TCHARs) will be returned.

	p_prefer_hexinput: [in/out]
		* As input, this matters only when T_cmdline has an single param, e.g.:
			
			EXENAME AB
		  
		  - If *p_prefer_hexinput==false, "AB" is considered a literal string,
		    so outbuf[] will contain two TCHARs "AB".
		  - If *p_prefer_hexinput==true, "AB" is considered a single TCHAR represented
		    in HEXRR of value 0xAB, so the outbuf[] will contain a single TCHAR.

		* As output, tells whether T_cmdline is considered literal or hex by the API.

		I think in most user test-program scenario, user don't need to care this
		p_prefer_hexinput and just pass nullptr for it.

*/
	//const TCHAR *T_cmdline = GetCommandLine();
	const WCHAR *W_cmdline = nullptr;

	if(outbuflen<=0)
		return nullptr;

	if(p_retlen)
		*p_retlen = 0;

	bool prefer_hexinput = false;
	if(p_prefer_hexinput)
	{
		prefer_hexinput = *p_prefer_hexinput;
		*p_prefer_hexinput = false;
	}

#ifdef UNICODE
	W_cmdline = T_cmdline;
#else
	WCHAR W_buf[1024] = {};
	W_cmdline = W_buf;
	MultiByteToWideChar(CP_ACP, 0, T_cmdline, -1, W_buf, ARRAYSIZE(W_buf));		
#endif

	int argc = 0;
	WCHAR **argv = CommandLineToArgvW(W_cmdline, &argc);
	// -- argv[0] is exepath itself.

	if(argc==2 && !prefer_hexinput)
	{
		// not hexform input:
#ifdef UNICODE
		_tcscpy_s(outbuf, outbuflen, argv[1]);
		int retlen = (int)wcslen(argv[1]);
#else
		int retlen = WideCharToMultiByte(CP_ACP, 0, argv[1], -1, outbuf, outbuflen, NULL, NULL);
#endif
		if(p_retlen)
			*p_retlen = retlen;

		LocalFree(argv);
		return outbuf;
	}

	// hexform input: (including argc==1 case)

	int cycles = min(outbuflen-1, argc-1);

	int i;
	for(i=1; i<=cycles; i++)
	{
		outbuf[i-1] = (TCHAR)wcstoul(argv[i], nullptr, 16);
	}

	// To make it caller friendly, we always append a NUL char, but don't count it.
	outbuf[cycles] = '\0';

	if(p_retlen)
		*p_retlen = cycles;

	if(p_prefer_hexinput)
		*p_prefer_hexinput = true;

	LocalFree(argv);
	return outbuf;
}


int_Minute util_GetTimeZoneOffset(void)
{
	TIME_ZONE_INFORMATION tzi = {0};
	GetTimeZoneInformation(&tzi);

	return -tzi.Bias;
}


int util_SimpleSysDpiScale(int std_pixels)
{
	// Consider input_pixels from 96dpi monitor,
	// Calculate(Return) pixels according to current XP-style DPI scaling.
	// Example: For 120 dpi monitor-setting, input_pixel is scaled up by 120/96 .

	static double s_sysdpiScaling = 0;
	if (s_sysdpiScaling == 0)
	{
		HDC hdc = GetDC(NULL);
		int sysdpi = GetDeviceCaps(hdc, LOGPIXELSX); // or GetDeviceCaps
		BOOL succ = ReleaseDC(NULL, hdc);

		s_sysdpiScaling = (double)sysdpi / 96;
	}

	return (int)(std_pixels * s_sysdpiScaling);
}

#define SIGINT_EndDialog 0x20261210
const TCHAR *gsz_Mark_EndDialog = _T("Mark_EndDialog-20260708");
UINT g_DLGBOX_END_MESSAGE = 0;

UINT util_RegisterEndDialogMessage()
{
	if(!g_DLGBOX_END_MESSAGE)
	{
		g_DLGBOX_END_MESSAGE = RegisterWindowMessage(gsz_Mark_EndDialog);
		if(!g_DLGBOX_END_MESSAGE) // not likely
			return 0;
	}

	return g_DLGBOX_END_MESSAGE;
}

bool util_PostEndDialogMessage(HWND hdlgbox)
{
	UINT msgval = util_RegisterEndDialogMessage();
	if(!msgval)
		return false;

	if(!IsWindow(hdlgbox))
		return false;

	BOOL succ = ::PostMessage(hdlgbox, msgval, 0, 0);
	if(succ)
	{ 
		succ = SetProp(hdlgbox, gsz_Mark_EndDialog, (HANDLE)SIGINT_EndDialog);
		if(succ)
			return true;
		else
			return false;
	}
	else
		return false;
}

bool util_IsEndDialog(HWND hdlgbox)
{
	UINT msgval = util_RegisterEndDialogMessage();
	if(!msgval)
		return false;

	HANDLE propval = GetProp(hdlgbox, gsz_Mark_EndDialog);
	if (propval)
	{
		assert(propval == (HANDLE)SIGINT_EndDialog);
		return true;
	}
	else 
		return false;
}


#endif // [IMPL]

#endif
