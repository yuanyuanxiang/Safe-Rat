#pragma once
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
// Windows 头文件
#include <windows.h>
#include <string>
#include <vector>
#include<time.h>
#include "base64/base64.h"
using namespace std;
#include "until.h"
#include"../../common/macros.h"
#include"RegEditEx.h"
#include"Public.h"

typedef enum _UCM_METHOD {
	UacMethodTest = 0,          //+
	UacMethodSysprep1 = 1,
	UacMethodSysprep2,
	UacMethodOobe,
	UacMethodRedirectExe,
	UacMethodSimda,
	UacMethodCarberp1,
	UacMethodCarberp2,
	UacMethodTilon,
	UacMethodAVrf,
	UacMethodWinsat,
	UacMethodShimPatch,
	UacMethodSysprep3,
	UacMethodMMC1,
	UacMethodSirefef,
	UacMethodGeneric,
	UacMethodGWX,
	UacMethodSysprep4,
	UacMethodManifest,
	UacMethodInetMgr,
	UacMethodMMC2,
	UacMethodSXS,
	UacMethodSXSConsent,        //+
	UacMethodDISM,              //+
	UacMethodComet,
	UacMethodEnigma0x3,
	UacMethodEnigma0x3_2,
	UacMethodExpLife,
	UacMethodSandworm,
	UacMethodEnigma0x3_3,
	UacMethodWow64Logger,       //+
	UacMethodEnigma0x3_4,
	UacMethodUiAccess,          //+
	UacMethodMsSettings,        //+
	UacMethodDiskSilentCleanup, //+
	UacMethodTokenMod,
	UacMethodJunction,          //+
	UacMethodSXSDccw,           //+
	UacMethodHakril,            //+
	UacMethodCorProfiler,       //+
	UacMethodCOMHandlers,
	UacMethodCMLuaUtil,         //+
	UacMethodFwCplLua,
	UacMethodDccwCOM,           //+
	UacMethodVolatileEnv,
	UacMethodSluiHijack,
	UacMethodBitlockerRC,
	UacMethodCOMHandlers2,
	UacMethodSPPLUAObject,
	UacMethodCreateNewLink,
	UacMethodDateTimeWriter,
	UacMethodAcCplAdmin,
	UacMethodDirectoryMock,     //+
	UacMethodShellSdclt,        //+
	UacMethodEgre55,
	UacMethodTokenModUiAccess,  //+
	UacMethodShellWSReset,
	UacMethodSysprep5,
	UacMethodEditionUpgradeMgr, //+
	UacMethodDebugObject,       //+
	UacMethodGlupteba,
	UacMethodShellChangePk,     //+
	UacMethodMsSettings2,       //+
	UacMethodNICPoison,         //+
	UacMethodIeAddOnInstall,    //+
	UacMethodWscActionProtocol, //+
	UacMethodFwCplLua2,         //+
	UacMethodMsSettingsProtocol,//+
	UacMethodMsStoreProtocol,   //+
	UacMethodPca,               //+
	UacMethodCurVer,            //+
	UacMethodNICPoison2,        //+
	UacMethodMsdt,              //+
	UacMethodDotNetSerial,      //+
	UacMethodVFServerTaskSched, //+
	UacMethodVFServerDiagProf,  //+
	UacMethodIscsiCpl,          //+
	UacMethodAtlHijack,         //+
	UacMethodMax,
	UacMethodInvalid = 0xabcdef
} UCM_METHOD;
