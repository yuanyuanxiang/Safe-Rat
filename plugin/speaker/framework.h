#pragma once
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
// Windows 头文件
#include <windows.h>
#include<time.h>
#include"../../common/macros.h"
#include"until.h"
#define SAFE_DELETE(p) { if(p) { delete (p);   (p)=NULL; } }
#define SAFE_DELETE_AR(p) { if(p) { delete[] (p);   (p)=NULL; } }
