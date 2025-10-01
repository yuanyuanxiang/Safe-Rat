// dllmain.cpp : 定义 DLL 应用程序的入口点。
#include "pch.h"

//导出函数 PluginDescript
extern "C" __declspec(dllexport) const char* PluginDescript()
{
	return "测试插件";
}

//导出函数 PluginStart
extern "C" __declspec(dllexport) const char* PluginStart()
{
	return "测试插件开始";
}

//导出函数 PluginEnd
extern "C" __declspec(dllexport) BOOL PluginEnd()
{
    MessageBoxA(0, "结束", 0, 0);
	return true;
}

//导出函数 PluginDelete
extern "C" __declspec(dllexport) BOOL PluginDelete()
{
    MessageBoxA(0, "删除", 0, 0);
	return true;
}

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

