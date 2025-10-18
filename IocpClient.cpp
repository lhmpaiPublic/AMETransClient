#include "StdAfx.h"
#include "IocpClient.h"


HWND CIocpClient::hWndParent=NULL;

CString strLogMsg = "";

CIocpClient::CIocpClient(HWND _hWndParent):
SendEvent(NULL)
,hSocket(NULL)
,bClientClose(false)
{
	hWndParent = _hWndParent;
}

CIocpClient::CIocpClient(void):
SendEvent(NULL)
,hSocket(NULL)
,bClientClose(false)
{
	hWndParent = NULL;
}

CIocpClient::~CIocpClient(void)
{
	bClientClose = true;
	closesocket(hSocket);
	WSACleanup();
}

int CIocpClient::CreateIocpClient()
{
    WSADATA wsaData;
    if(WSAStartup(MAKEWORD(2,2), &wsaData) != 0)
        ErrorHandling("WSAStartup() error!");
 
    hSocket = WSASocket(PF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
    if(hSocket == INVALID_SOCKET)
        ErrorHandling("socket() error");
 
    SOCKADDR_IN recvAddr;
    memset(&recvAddr, 0, sizeof(recvAddr));
    recvAddr.sin_family = AF_INET;
    recvAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    recvAddr.sin_port = htons(SERVERPORT);
 
    if(connect(hSocket, (SOCKADDR*)&recvAddr, sizeof(recvAddr)) == SOCKET_ERROR)
        ErrorHandling("connect() error!");

	SendEvent = WSACreateEvent();

	ClientSockData ClientData;
	ClientData.pbClose = &bClientClose;
	ClientData.phSocket = &hSocket;
	ClientData.pSendEvent = &SendEvent;

	_beginthreadex(NULL, 0, RecvThread, (LPVOID)&ClientData, 0, NULL);

	return 0;
}

unsigned int __stdcall CIocpClient::RecvThread(LPVOID pSocketData)
{
	ClientSockData ClientData = *(ClientSockData*) pSocketData;

    WSAOVERLAPPED overlapped;
    memset(&overlapped, 0, sizeof(overlapped));
 
    overlapped.hEvent = *ClientData.pSendEvent;
 
    WSABUF dataBuf;
    char message[1024] = {0,};
    int recvBytes = 0;
	int sendBytes = 0;
    int flags = 0;
	dataBuf.buf = message;
	dataBuf.len = 1024;

	CString strLogMsg = "";

	while(*ClientData.pbClose == false)
	{
		recvBytes = 0;
		flags = 0;
		sendBytes = 0;

		if(WSARecv(*ClientData.phSocket, &dataBuf, 1, (LPDWORD)&recvBytes, (LPDWORD)&flags, &overlapped, NULL) == SOCKET_ERROR)
		{
			if(WSAGetLastError() != WSA_IO_PENDING)
			{
				strLogMsg.Format(_T("에러메시지:  %s"), _T("WSASend() error : 종료합니다."));
				LogPostMessage(strLogMsg);

				PostMessage(hWndParent, WM_CLOSE, 0, (LPARAM)0);
			}
		}

		WSAWaitForMultipleEvents(1, ClientData.pSendEvent, TRUE, WSA_INFINITE, FALSE);  

		WSAGetOverlappedResult(*ClientData.phSocket, &overlapped, (LPDWORD)&recvBytes, FALSE, NULL);

		strLogMsg.Format(_T("수신된 바이트수: %d, 수신내용 : %s"), recvBytes, CString(dataBuf.buf));
		LogPostMessage(strLogMsg);
	}
	return 0;
}

void CIocpClient::SendData(CString strData)
{
	WSAOVERLAPPED overlapped;
	memset(&overlapped, 0, sizeof(overlapped));

	WSABUF dataBuf;
    char message[1024] = {0,};
	int sendBytes = 0;

	CStringA strSendData = strData;
	sprintf(message, "%s", strSendData);

	dataBuf.len = strlen(message);
    dataBuf.buf = message;

	if(WSASend(hSocket, &dataBuf, 1, (LPDWORD)&sendBytes, 0, &overlapped, NULL) == SOCKET_ERROR)
	{
		if(WSAGetLastError() != WSA_IO_PENDING)
			ErrorHandling("WSASend() error");
	}
}

void CIocpClient::ErrorHandling(char *message)
{
	CString strLogMsg = "";
	strLogMsg = message;
	LogPostMessage(strLogMsg);

    exit(1);
}

void CIocpClient::LogPostMessage(CString str)
{
	int len = str.GetLength()+1;
	TCHAR* _tbuf = new TCHAR[len];
	ZeroMemory(_tbuf, len);
	_stprintf_s(_tbuf, len, _T("%s"), str.GetBuffer());
	PostMessage(hWndParent, WM_LOGPOSTMSG, 0, (LPARAM)_tbuf);
}