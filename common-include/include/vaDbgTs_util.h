#ifndef __vaDbgTs_util_h_20251117_20260402_
#define __vaDbgTs_util_h_20251117_20260402_

#include <vaDbgTs.h>

#define  vaDBG_MAX_LEVEL       vaDbgTs_util_DEBUG
#include <CHHI_vaDBG_enter.h>  // obscure some vaDBG functions

namespace vaDbgTs_util {

class DbgEnterExit3
{
	// Print debug message on function Enter/Exit.
	// For Visual C++, just write this line as function's first statement:
	//
	//	vaDbgTs_util::DbgEnterExit3 objDbgEnterExit(_T(__FUNCTION__));
	// 
	// or use macro:
	//
	//	vaDBG3_DbgEnterExit;
	//
	// and you get the Enter/Exit message.

public:
	DbgEnterExit3(const TCHAR *funcname)
	{
		m_funcname = funcname;
		vaDBG4(_T("%s() >>>"), m_funcname);
	}

	~DbgEnterExit3()
	{
		vaDBG4(_T("%s() <<<"), m_funcname);
	}

private:
	const TCHAR *m_funcname;
};


} // namespace

#define vaDBG3_DbgEnterExit vaDbgTs_util::DbgEnterExit3 objDbgEnterExit(_T(__FUNCTION__));


#undef   vaDBG_MAX_LEVEL
#include <CHHI_vaDBG_leave.h>  // reinstate all vaDBG functions


#endif

