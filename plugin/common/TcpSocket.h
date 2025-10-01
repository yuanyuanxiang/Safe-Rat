#pragma once
#include "Manager.h"
#include "Buffer.h"	// Added by ClassView
#define HPSOCKET_STATIC_LIB
#include "HPSocket.h"
#include "SocketInterface.h"

#ifdef _WIN64
#pragma comment(lib, "zlib_x64.lib")
#ifdef _DEBUG
#pragma comment(lib, "HPSocket_x64D.lib")
#else
#pragma comment(lib, "HPSocket_x64.lib")
#endif
#else
#pragma comment(lib, "zlib.lib")
#ifdef _DEBUG
#pragma comment(lib, "HPSocket_D.lib")
#else
#pragma comment(lib, "HPSocket.lib")
#endif
#endif


class CClientSocket :  public CTcpClientListener
{
	friend class CManager;
public:
	CClientSocket(void);
	~CClientSocket(void);

	CBuffer m_CompressionBuffer;		//—πÀı
	CBuffer m_DeCompressionBuffer;		//Ω‚—π
	CBuffer m_WriteBuffer;				//–¥»Î
	char m_szLocalIP[128];

	CTcpPackClientPtr m_TcpClient;
	HANDLE m_hEvent;
	CManager* m_pManager;

	void Disconnect();
	bool Connect(LPCTSTR lpszHost, UINT nPort);
	BOOL  Send(LPBYTE lpData, UINT nSize);
	BOOL SendWithSplit(LPBYTE lpData, UINT nSize, UINT nSplitSize);
	void SetManagerCallBack(CManager* pManager);
	void run_event_loop();
	BOOL IsRunning();

	virtual EnHandleResult OnConnect(ITcpClient* pSender, CONNID dwConnID);
	virtual EnHandleResult OnSend(ITcpClient* pSender, CONNID dwConnID, const BYTE* pData, int iLength);
	virtual EnHandleResult OnReceive(ITcpClient* pSender, CONNID dwConnID, const BYTE* pData, int iLength);
	virtual EnHandleResult OnClose(ITcpClient* pSender, CONNID dwConnID, EnSocketOperation enOperation, int iErrorCode);
};



