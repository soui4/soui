// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//  are changed infrequently
//

#pragma once
#ifndef WP_STDAFX_H
#define WP_STDAFX_H

#define  _CRT_SECURE_NO_WARNINGS
#define	 DLL_SOUI
#include <souistd.h>
#include <core/SHostDialog.h>
#include <control/SMessageBox.h>
#include <control/SouiCtrls.h>
#include <res.mgr/SObjDefAttr.h>
#include <com-cfg.h>
#include "resource.h"
#define R_IN_CPP	//定义这个开关来
#include "res/resource.h"
using namespace SOUI;

#include <helper/SAdapterBase.h>
#include <event/SNotifyCenter.h>
#include <json/json.h>

#include <string>
#include <map>
#include <vector>
#include <set>
#include <list>
using namespace std;

#include "events.h"
#include "ui/ProgressRing.h"
#include "core/TaskCenter.h"
#endif // WP_STDAFX_H
