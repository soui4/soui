#ifndef __SHTTPCLIENT_CAPI_H__
#define __SHTTPCLIENT_CAPI_H__


#define SOUI_CAPI_BASE_ONLY
#include "soui-capi.h"
#undef SOUI_CAPI_BASE_ONLY
#include "../SHttpClient-i.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * C API Helper Macros for SHttpClient Interfaces
 * These macros provide C-style function call syntax for C++ interface methods
 */

/** IHttpCallback C API Macros */
#define IHttpCallback_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IHttpCallback_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IHttpCallback_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IHttpCallback_OnDownloadCallback(This, state, nTotalSize, nLoadSize) \
    ((This)->lpVtbl->OnDownloadCallback(This, state, nTotalSize, nLoadSize))

/** IHttpClient C API Macros */
#define IHttpClient_AddRef(This) \
    ((This)->lpVtbl->AddRef(This))

#define IHttpClient_Release(This) \
    ((This)->lpVtbl->Release(This))

#define IHttpClient_OnFinalRelease(This) \
    ((This)->lpVtbl->OnFinalRelease(This))

#define IHttpClient_SetHeader(This, pszKey, pszValue) \
    ((This)->lpVtbl->SetHeader(This, pszKey, pszValue))

#define IHttpClient_SetDownloadCallback(This, pCallback) \
    ((This)->lpVtbl->SetDownloadCallback(This, pCallback))

#define IHttpClient_DownloadFile(This, lpUrl, lpFilePath) \
    ((This)->lpVtbl->DownloadFile(This, lpUrl, lpFilePath))

#define IHttpClient_GetErrorCode(This) \
    ((This)->lpVtbl->GetErrorCode(This))

#define IHttpClient_Request(This, result, lpUrl, type, lpPostData, lpHeader) \
    ((This)->lpVtbl->Request(This, result, lpUrl, type, lpPostData, lpHeader))

#define IHttpClient_Request2(This, out, lpUrl, type, lpPostData, dwDataLen, lpHeader) \
    ((This)->lpVtbl->Request2(This, out, lpUrl, type, lpPostData, dwDataLen, lpHeader))

#define IHttpClient_SetTimeOut(This, dwConnectTime, dwSendTime, dwRecvTime) \
    ((This)->lpVtbl->SetTimeOut(This, dwConnectTime, dwSendTime, dwRecvTime))

#define IHttpClient_GetHttpCode(This) \
    ((This)->lpVtbl->GetHttpCode(This))

#define IHttpClient_GetCookie(This, out, lpUrl) \
    ((This)->lpVtbl->GetCookie(This, out, lpUrl))

#ifdef __cplusplus
}
#endif

/* ===== BEGIN SOUI C ABI EXPORT DECLARATIONS (generated) ===== */
#ifdef __cplusplus
extern "C" {
#endif

/* ===== IConnListener ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnListener_AddRef(soui_IConnListener *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnListener_Release(soui_IConnListener *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_OnFinalRelease(soui_IConnListener *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_onConnected(soui_IConnListener *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_onConnError(soui_IConnListener *self, const char * errStr);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_onDisconnect(soui_IConnListener *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_onDataSent(soui_IConnListener *self, soui_int32 nMsgId);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnListener_onDataRecv(soui_IConnListener *self, const void * data, soui_int32 len, soui_bool bBinary);

/* ===== IConnection ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnection_AddRef(soui_IConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnection_Release(soui_IConnection *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IConnection_OnFinalRelease(soui_IConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnection_isValid(soui_IConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnection_sendText(soui_IConnection *self, const char * text, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IConnection_sendBinary(soui_IConnection *self, const void * data, soui_int32 nLen);

/* ===== IHttpCallback ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHttpCallback_AddRef(soui_IHttpCallback *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHttpCallback_Release(soui_IHttpCallback *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHttpCallback_OnFinalRelease(soui_IHttpCallback *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHttpCallback_OnDownloadCallback(soui_IHttpCallback *self, soui_DownloadState state, soui_uint64 nTotalSize, soui_uint64 nLoadSize);

/* ===== IHttpClient ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHttpClient_AddRef(soui_IHttpClient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHttpClient_Release(soui_IHttpClient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHttpClient_OnFinalRelease(soui_IHttpClient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHttpClient_SetHeader(soui_IHttpClient *self, const char * pszKey, const char * pszValue);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHttpClient_SetDownloadCallback(soui_IHttpClient *self, soui_IHttpCallback * pCallback);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHttpClient_DownloadFile(soui_IHttpClient *self, const char * lpUrl, const char * lpFilePath);
SOUI_CAPI soui_HttpError SOUI_CAPI_CALL soui_IHttpClient_GetErrorCode(soui_IHttpClient *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHttpClient_Request(soui_IHttpClient *self, soui_IStringA * result, const char * lpUrl, soui_RequestType type, const char * lpPostData, const char * lpHeader);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHttpClient_Request2(soui_IHttpClient *self, soui_IStringA * out, const char * lpUrl, soui_RequestType type, void * lpPostData, soui_uint32 dwDataLen, const char * lpHeader);
SOUI_CAPI void SOUI_CAPI_CALL soui_IHttpClient_SetTimeOut(soui_IHttpClient *self, soui_int32 dwConnectTime, soui_int32 dwSendTime, soui_int32 dwRecvTime);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IHttpClient_GetHttpCode(soui_IHttpClient *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IHttpClient_GetCookie(soui_IHttpClient *self, soui_IStringA * out, const char * lpUrl);

/* ===== INetwork ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INetwork_AddRef(soui_INetwork *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_INetwork_Release(soui_INetwork *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_INetwork_OnFinalRelease(soui_INetwork *self);
SOUI_CAPI soui_ITcpClientSocket * SOUI_CAPI_CALL soui_INetwork_CreateTcpClientSocket(soui_INetwork *self);
SOUI_CAPI soui_IUdpSocket * SOUI_CAPI_CALL soui_INetwork_CreateUdpSocket(soui_INetwork *self);
SOUI_CAPI soui_ITcpServerSocket * SOUI_CAPI_CALL soui_INetwork_CreateTcpServerSocket(soui_INetwork *self);

/* ===== ISvrConnection ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_AddRef(soui_ISvrConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_Release(soui_ISvrConnection *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrConnection_OnFinalRelease(soui_ISvrConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_isValid(soui_ISvrConnection *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_sendText(soui_ISvrConnection *self, const char * text, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_sendBinary(soui_ISvrConnection *self, const void * data, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_sendBinary2(soui_ISvrConnection *self, soui_uint32 dwType, const void * data, soui_int32 nLen);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrConnection_close(soui_ISvrConnection *self, const char * reason);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrConnection_setId(soui_ISvrConnection *self, soui_int32 id);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_getId(soui_ISvrConnection *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrConnection_setGroupId(soui_ISvrConnection *self, soui_int32 id);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrConnection_getGroupId(soui_ISvrConnection *self);

/* ===== ISvrListener ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrListener_AddRef(soui_ISvrListener *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ISvrListener_Release(soui_ISvrListener *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrListener_OnFinalRelease(soui_ISvrListener *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ISvrListener_onConnected(soui_ISvrListener *self, soui_ISvrConnection * pConn, const char * uriPath, const char * uriArgs);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrListener_onConnError(soui_ISvrListener *self, soui_ISvrConnection * pConn, const char * errStr);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrListener_onDisconnect(soui_ISvrListener *self, soui_ISvrConnection * pConn);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrListener_onDataSent(soui_ISvrListener *self, soui_ISvrConnection * pConn, soui_int32 nMsgId);
SOUI_CAPI void SOUI_CAPI_CALL soui_ISvrListener_onDataRecv(soui_ISvrListener *self, soui_ISvrConnection * pConn, const void * data, soui_int32 len, soui_bool bBinary);

/* ===== ITcpClientSocket ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpClientSocket_AddRef(soui_ITcpClientSocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpClientSocket_Release(soui_ITcpClientSocket *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITcpClientSocket_OnFinalRelease(soui_ITcpClientSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_Create(soui_ITcpClientSocket *self, const char * ip, soui_uint16 port);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_CreateIpV4(soui_ITcpClientSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_Connect(soui_ITcpClientSocket *self, const char * ip, soui_uint16 port);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_ConnectTimeout(soui_ITcpClientSocket *self, const char * ip, soui_uint16 port, soui_uint32 timeout);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_ConnectAsync(soui_ITcpClientSocket *self, const char * ip, soui_uint16 port);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_IsConnected(soui_ITcpClientSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_Send(soui_ITcpClientSocket *self, const void * data, soui_uint32 length, soui_uint32 * sentlen);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpClientSocket_Recv(soui_ITcpClientSocket *self, void * data, soui_uint32 * length);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpClientSocket_SetBlocking(soui_ITcpClientSocket *self, soui_bool blocking);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITcpClientSocket_Close(soui_ITcpClientSocket *self);
SOUI_CAPI const char * SOUI_CAPI_CALL soui_ITcpClientSocket_GetRemoteIP(soui_ITcpClientSocket *self);
SOUI_CAPI soui_uint16 SOUI_CAPI_CALL soui_ITcpClientSocket_GetRemotePort(soui_ITcpClientSocket *self);

/* ===== ITcpServerSocket ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpServerSocket_AddRef(soui_ITcpServerSocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpServerSocket_Release(soui_ITcpServerSocket *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITcpServerSocket_OnFinalRelease(soui_ITcpServerSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpServerSocket_Create(soui_ITcpServerSocket *self, const char * ip, soui_uint16 port);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITcpServerSocket_Close(soui_ITcpServerSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITcpServerSocket_Listen(soui_ITcpServerSocket *self, soui_uint32 count);
SOUI_CAPI soui_ITcpClientSocket * SOUI_CAPI_CALL soui_ITcpServerSocket_Accept(soui_ITcpServerSocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpServerSocket_GetClientSocketCount(soui_ITcpServerSocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITcpServerSocket_GetClientSocketsRef(soui_ITcpServerSocket *self, soui_ITcpClientSocket ** sockets, soui_uint32 count);

/* ===== ITimerGenerator ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITimerGenerator_AddRef(soui_ITimerGenerator *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_ITimerGenerator_Release(soui_ITimerGenerator *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimerGenerator_OnFinalRelease(soui_ITimerGenerator *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimerGenerator_start(soui_ITimerGenerator *self, soui_ITimerListener * pListener);
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimerGenerator_stop(soui_ITimerGenerator *self);
SOUI_CAPI soui_uintptr SOUI_CAPI_CALL soui_ITimerGenerator_setTimer(soui_ITimerGenerator *self, soui_uintptr uTimerID, soui_uint32 uIntervalMs, soui_bool bRepeat);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_ITimerGenerator_killTimer(soui_ITimerGenerator *self, soui_uintptr uTimerID);

/* ===== ITimerListener ===== */
SOUI_CAPI void SOUI_CAPI_CALL soui_ITimerListener_onTimer(soui_ITimerListener *self, soui_uintptr uTimerID);

/* ===== IUdpSocket ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IUdpSocket_AddRef(soui_IUdpSocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IUdpSocket_Release(soui_IUdpSocket *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IUdpSocket_OnFinalRelease(soui_IUdpSocket *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IUdpSocket_Create(soui_IUdpSocket *self, const char * ip, soui_uint16 port);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IUdpSocket_SendTo(soui_IUdpSocket *self, const char * ip, soui_uint16 port, const void * data, soui_uint32 length, soui_int32 * sentlen);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IUdpSocket_RecvFrom(soui_IUdpSocket *self, char * ip, soui_uint16 * port, void * data, soui_uint32 * length);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IUdpSocket_SetBlocking(soui_IUdpSocket *self, soui_bool blocking);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IUdpSocket_SetBufLength(soui_IUdpSocket *self, soui_uint32 len);
SOUI_CAPI void SOUI_CAPI_CALL soui_IUdpSocket_Close(soui_IUdpSocket *self);

/* ===== IWebsocket ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWebsocket_AddRef(soui_IWebsocket *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWebsocket_Release(soui_IWebsocket *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWebsocket_OnFinalRelease(soui_IWebsocket *self);
SOUI_CAPI soui_IWsClient * SOUI_CAPI_CALL soui_IWebsocket_CreateWsClient(soui_IWebsocket *self, soui_IConnListener * pListener);
SOUI_CAPI soui_IWsServer * SOUI_CAPI_CALL soui_IWebsocket_CreateWsServer(soui_IWebsocket *self, soui_ISvrListener * pListener);
SOUI_CAPI soui_ITimerGenerator * SOUI_CAPI_CALL soui_IWebsocket_CreateTimerGenerator(soui_IWebsocket *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWebsocket_SetLogCallback(soui_IWebsocket *self, soui_ws_log_callback cb);

/* ===== IWsClient ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_AddRef(soui_IWsClient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_Release(soui_IWsClient *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsClient_OnFinalRelease(soui_IWsClient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_isValid(soui_IWsClient *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_sendText(soui_IWsClient *self, const char * text, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_sendBinary(soui_IWsClient *self, const void * data, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_sendBinary2(soui_IWsClient *self, soui_uint32 dwType, const void * data, soui_int32 nLen);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsClient_connectTo(soui_IWsClient *self, const char * pszSvr, const char * pszPath, soui_uint16 nPort, const char * pszProtocol, soui_client_option option);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsClient_disconnect(soui_IWsClient *self);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWsClient_wait(soui_IWsClient *self, soui_int32 timeoutMs);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsClient_blockReceive(soui_IWsClient *self, soui_bool bBlock);

/* ===== IWsServer ===== */
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsServer_AddRef(soui_IWsServer *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsServer_Release(soui_IWsServer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsServer_OnFinalRelease(soui_IWsServer *self);
SOUI_CAPI soui_int32 SOUI_CAPI_CALL soui_IWsServer_start(soui_IWsServer *self, soui_uint16 port, const char * protocolName, soui_svr_option option, soui_svr_ping_cfg pingCfg);
SOUI_CAPI soui_bool SOUI_CAPI_CALL soui_IWsServer_wait(soui_IWsServer *self, soui_int32 timeout);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsServer_quit(soui_IWsServer *self);
SOUI_CAPI void SOUI_CAPI_CALL soui_IWsServer_postServiceTask(soui_IWsServer *self, const soui_IRunnable * task);

#ifdef __cplusplus
}
#endif
/* ===== END SOUI C ABI EXPORT DECLARATIONS ===== */
#endif /**< __SHTTPCLIENT_CAPI_H__ */
