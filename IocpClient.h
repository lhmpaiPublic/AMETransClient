#pragma once


#define SERVERPORT 2738


typedef struct
{
    bool *pbClose;
    SOCKET *phSocket;
	WSAEVENT *pSendEvent;

} ClientSockData, *LPClientSockData;

class CIocpClient
{
public:
	CIocpClient(HWND _hWndParent);
	CIocpClient(void);
	~CIocpClient(void);

	void ErrorHandling(char *message);
	int CreateIocpClient();

	void SendData(CString strData);

	static unsigned int __stdcall RecvThread(LPVOID pSocketData);

	static void LogPostMessage(CString str);

	static HWND hWndParent;

	WSAEVENT SendEvent;

	SOCKET hSocket;

	bool bClientClose;
};
