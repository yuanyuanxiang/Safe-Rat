
#include <winsock2.h>
#include <list>
#include <string>
#include "Manager.h"
using namespace std;

#pragma once



typedef struct
{
	UINT	nFileSize;	// 文件大小
	UINT	nSendSize;	// 已发送大小
}SENDFILEPROGRESS, * PSENDFILEPROGRESS;

typedef struct
{
	DWORD	dwSizeHigh;
	DWORD	dwSizeLow;
}FILESIZE;


typedef struct
{
	TCHAR SearchFileName[MAX_PATH];
	TCHAR SearchPath[MAX_PATH];
	BOOL bEnabledSubfolder;
}FILESEARCH;


class CFileManager : public CManager
{
public:
	void OnReceive(LPBYTE lpBuffer, UINT nSize);
	UINT SendDriveList();									//发送驱动器列表
	CFileManager(CClientSocket* pClient);					
	virtual ~CFileManager();
private:
	list <string> m_UploadList;		
	UINT m_nTransferMode;									//文件传输方式
	HANDLE m_hFileSend;
	HANDLE m_hFileRecv;
	TCHAR m_strCurrentProcessFileName[MAX_PATH];	// 当前正在处理的文件
	__int64 m_nCurrentProcessFileLength;			// 当前正在处理的文件的长度
	HANDLE ImpersonateLoggedOnUserWrapper();
	bool MakeSureDirectoryPathExists(LPCTSTR pszDirPath);
	bool UploadToRemote(LPBYTE lpBuffer);
	bool FixedUploadList(LPCTSTR lpszDirectory);
	void StopTransfer(BOOL bIsUpload);
	UINT SendFilesList(TCHAR* lpszDirectory);
	bool DeleteDirectory(LPCTSTR lpszDirectory);
	UINT SendFileSize(LPCTSTR lpszFileName);
	void SendFileData(LPBYTE lpBuffer);
	void CreateFolder(LPBYTE lpBuffer);
	void Rename(LPBYTE lpBuffer);
	int	 SendToken(BYTE bToken);

	void CreateLocalRecvFile(LPBYTE lpBuffer);
	void SetTransferMode(LPBYTE lpBuffer);
	void GetFileData();
	void WriteLocalRecvFile(LPBYTE lpBuffer, UINT nSize);
	void UploadNext();

protected:

	HANDLE m_hWorkThread;
	BOOL bIsStopSearch;
	FILESEARCH filesearch;

	void StopSearchTheard();
	void SendSearchFilesList(LPCTSTR str);
	static void WINAPI FindFileThread(LPVOID lparam);
	void FindFileInDir(TCHAR* rootDir, TCHAR* searchfilename, BOOL bEnabledSubfolder);
};

