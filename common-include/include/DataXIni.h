#ifndef __CHHI__DataXIni_h_
#define __CHHI__DataXIni_h_
#define __CHHI__DataXIni_h_created_ 20260508
#define __CHHI__DataXIni_h_updated_ 20261014


#include <hashdict.h>
#include <SimpleIniEx.h>
#include <DataXString.h>
#include <TScalableArray.h>


////////////////////////////////////////////////////////////////////////////
//-- namespace datax { 
////////////////////////////////////////////////////////////////////////////
// Place API function declarations in this namespace.

class DataXIni
{
public:
	DataXIni() {}

	void AddItem(const TCHAR *secname, const TCHAR *keyname, IDataXString *pdatax);

	enum LoadHow_et { LoadMergeAll=1, LoadFirstFound=2 , LoadFinalFound=3};

	void LoadIni(const TCHAR* const ar_inifiles[], int nfiles, bool isLoadFresh,
		LoadHow_et how=LoadMergeAll);
	
	bool SaveIni(bool is_force=false, Sdring *pSavedToFile=nullptr); 
	// -- If is_force==false and all data are not dirty, INI file writing is skipped.
	// -- pSavedToFile tells the INI filepath saved, would be one of ar_inifiles[], converted to abs path

	void ResetDefault();

protected:
	static void ResetItemvalFromIni(IDataXString *pdatax, SimpleIniEx &ini, 
		const TCHAR *secname, const TCHAR *keyname);
		// [2026-09-20] oldname: LoadItemvalFromIni

private:
	struct IniItem_st
	{
		// index into msa_sections[], avoid storing duplicate section-name string
		int idx_secname; 

		Sdring keyname;       // key-name for an INI item
		IDataXString *pdatax; // dynamic data for this INI item
	};

private:
	SimpleIniEx m_ini;
	
	TScalableArray<Sdring> msa_sections;
	chjds::hashdict<int> m_sec2idx; // query section-name for its idx into msa_sections[]

	TScalableArray<IniItem_st> msa_items;
};


template<typename TU, typename FORMAT = XStringFormatDefault>
class DataXString_BindIni : public DataXString<TU, FORMAT>
{
	// Disable copy-ctor and move-ctor
	DataXString_BindIni(const DataXString_BindIni&) = delete;
	DataXString_BindIni(DataXString_BindIni&&) = delete;

protected:
	DataXIni& m_xini; // m_xini not used here, just for child-class convenience.

public:
	using Base = DataXString<TU, FORMAT>;

public:
	DataXString_BindIni() : m_xini( *(DataXIni*)nullptr ) {}

	DataXString_BindIni(
		DataXIni& xini, const TCHAR *secname, const TCHAR *keyname,
		const TCHAR* default_str=nullptr)
		:
		m_xini(xini), Base(default_str) // the value to use if missing from INI 
	{
		xini.AddItem(secname, keyname, this);
	}

	DataXString_BindIni(
		DataXIni& xini, const TCHAR *secname, const TCHAR *keyname,
		const TU& default_val)
		:
		m_xini(xini), Base(default_val)
	{
		xini.AddItem(secname, keyname, this);
	}

	using Base::operator=;
};



template<typename TU, typename FORMAT = XStringFormatDefault>
class DataXString_AutoSaveIni : public DataXString_BindIni<TU, FORMAT>
{
	// When assigning TU value to this object, INI save() is automatically called.

public:
	using Base = DataXString_BindIni<TU, FORMAT>;
	using Base::Base;
	using Base::operator=;

public: // new for _AutoSaveIni
	virtual SetValue_ret SetValue(TU&& val) cxx11_override
	{
		// This overrides DataXString's SetValue() .

		SetValue_ret svret = Base::SetValue(std::move(val));

		if (svret == SetNew)
		{
			m_xini.SaveIni();
		}

		return svret;
	}
};

// [2026-10-14] Difference btw DataXString_BindIni and DataXString_AutoSaveIni:
// * If user calls `obj_BindIni=some_value`, obj_BindIni's internal string-form data
//   is modified, but the associated iniobj is not touched yet.
//   User can later manually call xini.SaveIni() to flush dirty value to iniobj and
//   modify the actual INI file.
// * If user calls `obj_AutoSaveIni=somevalue`, xini.SaveIni() will be called immediately.



////////////////////////////////////////////////////////////////////////////
//-- } // namespace datax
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


#if defined(DataXIni_IMPL) || (defined CHHI_ALL_IMPL && !defined CHHI_ALL_IMPL_HIDE_DataXIni) // [IMPL]


// >>> Include headers required by this lib's implementation

#include <new>
#include <assert.h>
//#include <commdefs.h> // for Uint, Uint64, enum bitwise-OR etc
//#include <snTprintf.h>

// <<< Include headers required by this lib's implementation



#define  vaDBG_MAX_LEVEL       DataXIni_DEBUG
#include <CHHI_vaDBG_enter.h>  // obscure some vaDBG functions


////////////////////////////////////////////////////////////////////////////
//-- namespace datax {
////////////////////////////////////////////////////////////////////////////
// Place API function Implementation in this namespace.


void DataXIni::AddItem(const TCHAR *secname, const TCHAR *keyname, IDataXString *pdatax)
{
	int nsecs = msa_sections.CurrentEles();

	// Query secname for 'idx into msa_sections[]'
	int secidx = *m_sec2idx.setdefault(secname, nsecs);

	if(secidx==nsecs) // secname is not recorded yet
	{
		msa_sections.SetEleQuan(secidx + 1, true);
		new(&msa_sections[secidx]) Sdring(secname);
	}

	IniItem_st item = {secidx, Sdring(keyname), pdatax};
	
	// User should avoid adding the same keyname twice.
	int nitems = msa_items.CurrentEles();
	msa_items.SetEleQuan(nitems+1, true);
	new(&msa_items[nitems]) IniItem_st(std::move(item));

	ResetItemvalFromIni(pdatax, m_ini, secname, keyname);
}


void DataXIni::LoadIni(const TCHAR* const ar_inifiles[], int nfiles, bool isLoadFresh,
	LoadHow_et how)
{
	SimpleIniEx::LoadHow_et inihow = SimpleIniEx::LoadMerge;
	if(how==LoadMergeAll)
		inihow = SimpleIniEx::LoadMerge;
	else if(how==LoadFirstFound)
		inihow = SimpleIniEx::LoadFirst;
	else if(how==LoadFinalFound)
		inihow = SimpleIniEx::LoadFinal;

	m_ini.load_cascade(ar_inifiles, nfiles, inihow);

	// Cycle through existing items, check if each that appears in the INI,
	// load its corresponding INI-stored values.

	int nitems = msa_items.CurrentEles();
	for(int i=0; i<nitems; i++)
	{
		IniItem_st &item = msa_items[i];
		const TCHAR *secname = msa_sections[item.idx_secname].c_str();
		Sdring itemval;

		if(isLoadFresh)
		{
			// LoadFresh means: If some option is not provided by INI, 
			// we should restore its runtime value to hard-coded default.

			ResetItemvalFromIni(item.pdatax, m_ini, secname, item.keyname);
		}
		else
		{
			// Not-fresh means Increment: If some option is not provided by INI,
			// we should keep it current runtime value(in `item.pdatax`).

			if (m_ini.has_key(secname, item.keyname))
			{
				Sdring itemval = m_ini.get(secname, item.keyname);
				item.pdatax->SetValueByString(itemval, false);
			}
		}
	} // for
}


bool DataXIni::SaveIni(bool is_force, Sdring *pSavedToFile)
{
	DEFAULT_PTR_OUTPUT(pSavedToFile, nullptr)

	// Cycle through existing items. For each dirty item, sync its value back into INI.
	
	int nitems = msa_items.CurrentEles();

	if(!is_force)
	{
		// Check for dirty-flags. If no no dirty, we just do nothing.
		int dirties = 0;
		for (int i = 0; i < nitems; i++)
		{
			IniItem_st &item = msa_items[i];
			if (item.pdatax->IsDirty())
				dirties++;
		}
		if (dirties == 0)
		{
			vaDBG3(_T("DataXIni::SaveIni() : No item is dirty, do nothing."));
			return true;
		}
	}

	for(int i=0; i<nitems; i++)
	{
		IniItem_st &item = msa_items[i];
		const TCHAR *secname = msa_sections[item.idx_secname].c_str();

		if (item.pdatax->IsDirty())
		{
			Sdring itemval = item.pdatax->GetValueAsString();
			m_ini.set(secname, item.keyname, itemval);

			vaDBG2(_T("DataXIni::SaveIni() : Flush to INI dirty key '%s'='%s'"), item.keyname.c_str(), itemval.c_str());
		}
	}

	bool succ = m_ini.save_cascade(pSavedToFile);
	if (!succ)
		return false;

	// Clear dirty flags for items.
	for(int i=0; i<nitems; i++)
	{
		IniItem_st &item = msa_items[i];
		item.pdatax->SetDirty(false);
	}

	return true;
}


void DataXIni::ResetDefault()
{
	// Cycle through existing items, reset each to program Default.
	// INI content is cleared, to indicate that everything is from program Default.
	// Yes, I choose NOT to write default values to INI file. 
	// Benefit of user having an empty INI: 
	// Running new-version of a program will automatically receive new Defaults.

	int nitems = msa_items.CurrentEles();
	for(int i=0; i<nitems; i++)
	{
		IniItem_st &item = msa_items[i];
		const TCHAR *secname = msa_sections[item.idx_secname].c_str();

		item.pdatax->SetValueToDefault(); // dirty cleared internally

		m_ini.del_key(secname, item.keyname);
	}

	m_ini.save_cascade();
}


//static 
void DataXIni::ResetItemvalFromIni(IDataXString *pdatax, SimpleIniEx &ini,
	const TCHAR *secname, const TCHAR *keyname)
{
	// [2026-05-18] Historical note:
	// This had been implemented as (yesterday):
	//   itemval = m_ini.get_default(secname, item.keyname, item.pdatax->GetDefault());
	//   pdatax->SetValueByString(itemval, false);
	//
	// That was inappropriate, bcz LiveUicXString.h does NOT want item.pdatax->GetDefault(),
	// but want his own LiveUic-stored default value .

	if (ini.has_key(secname, keyname))
	{
		Sdring itemval = ini.get(secname, keyname);
		pdatax->SetValueByString(itemval, false);
	}
	else
	{
		pdatax->SetValueToDefault();
	}
}


////////////////////////////////////////////////////////////////////////////
//-- } // namespace datax
////////////////////////////////////////////////////////////////////////////



#undef   vaDBG_MAX_LEVEL
#include <CHHI_vaDBG_leave.h>  // reinstate all vaDBG functions


#endif // [IMPL]


#endif // include once guard
