#include "stdafx.h"
#include "ConnectServerProtocol.h"
#include "ClientManager.h"
#include "ConnectServer.h"
#include "Log.h"
#include "Protect.h"
#include "ServerList.h"
#include "SocketManager.h"
#include "Util.h"

void ConnectServerProtocolCore(int index,BYTE head,BYTE* lpMsg,int size) // OK
{
	PROTECT_START

	gClientManager[index].m_PacketTime = GetTickCount();

	switch(head)
	{
		case 0xF1:
			switch(lpMsg[3])
			{
				case 0x12:
					if(size >= sizeof(PMSG_REGISTER_ACCOUNT_RECV))
					{
						CCRegisterAccountRecv((PMSG_REGISTER_ACCOUNT_RECV*)lpMsg,index);
					}
					else
					{
						CCRegisterAccountResultSend(index,3);
					}
					break;
			}
			break;
		case 0xF4:
			switch(lpMsg[3])
			{
				case 0x03:
					CCServerInfoRecv((PMSG_SERVER_INFO_RECV*)lpMsg,index);
					break;
				case 0x06:
					CCServerListRecv((PMSG_SERVER_LIST_RECV*)lpMsg,index);
					break;
			}
			break;
	}

	PROTECT_FINAL
}

void CCServerInfoRecv(PMSG_SERVER_INFO_RECV* lpMsg,int index) // OK
{
	if(gServerList.CheckJoinServerState() == 0)
	{
		return;
	}

	SERVER_LIST_INFO* lpServerListInfo = gServerList.GetServerListInfo(lpMsg->ServerCode);

	if(lpServerListInfo == 0)
	{
		return;
	}

	if(lpServerListInfo->ServerShow == 0 || lpServerListInfo->ServerState == 0)
	{
		return;
	}

	PMSG_SERVER_INFO_SEND pMsg;

	pMsg.header.set(0xF4,0x03,sizeof(pMsg));

	memcpy(pMsg.ServerAddress,lpServerListInfo->ServerAddress,sizeof(pMsg.ServerAddress));

	pMsg.ServerPort = lpServerListInfo->ServerPort;

	gSocketManager.DataSend(index,(BYTE*)&pMsg,pMsg.header.size);
}

static void RegisterPacketArgumentDecrypt(char* out_buff,char* in_buff,int size)
{
	BYTE XorTable[3] = {0xFC,0xCF,0xAB};

	for(int n=0;n < size;n++)
	{
		out_buff[n] = in_buff[n]^XorTable[n%3];
	}
}

static void RegisterCopyString(char* out_buff,int out_size,char* in_buff,int in_size,bool decrypt)
{
	memset(out_buff,0,out_size);

	int size = ((out_size-1) < in_size)?(out_size-1):in_size;

	if(decrypt == 0)
	{
		memcpy(out_buff,in_buff,size);
	}
	else
	{
		RegisterPacketArgumentDecrypt(out_buff,in_buff,size);
	}

	out_buff[out_size-1] = 0;
}

static bool RegisterIsAlphaNumeric(char ch)
{
	return ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'));
}

static bool RegisterIsTextSafe(const char* text,int minLength,int maxLength)
{
	int length = (int)strlen(text);

	if(length < minLength || length > maxLength)
	{
		return false;
	}

	for(int n=0;n < length;n++)
	{
		if(RegisterIsAlphaNumeric(text[n]) == 0)
		{
			return false;
		}
	}

	return true;
}

static bool RegisterIsEmailCharSafe(char ch)
{
	return (RegisterIsAlphaNumeric(ch) != 0 || ch == '@' || ch == '.' || ch == '_' || ch == '-' || ch == '+');
}

static bool RegisterIsEmailValid(const char* text)
{
	int length = (int)strlen(text);
	bool hasAt = false;
	bool hasDotAfterAt = false;

	if(length < 5 || length > 50)
	{
		return false;
	}

	for(int n=0;n < length;n++)
	{
		char ch = text[n];

		if(RegisterIsEmailCharSafe(ch) == 0)
		{
			return false;
		}

		if(ch == '@')
		{
			if(hasAt != 0 || n == 0 || n == (length-1))
			{
				return false;
			}

			hasAt = true;
		}
		else if(hasAt != 0 && ch == '.')
		{
			hasDotAfterAt = true;
		}
	}

	return (hasAt != 0 && hasDotAfterAt != 0);
}

static void RegisterSqlLog(SQLSMALLINT HandleType,SQLHANDLE Handle,const char* context)
{
	SQLCHAR state[6] = {0};
	SQLCHAR message[256] = {0};
	SQLINTEGER nativeError = 0;
	SQLSMALLINT messageLength = 0;

	if(SQLGetDiagRecA(HandleType,Handle,1,state,&nativeError,message,sizeof(message),&messageLength) == SQL_SUCCESS)
	{
		LogAdd(LOG_RED,"[RegisterIngame] SQL %s State(%s): %s",context,state,message);
	}
	else
	{
		LogAdd(LOG_RED,"[RegisterIngame] SQL %s failed",context);
	}
}

static bool RegisterSqlOpen(SQLHENV* env,SQLHDBC* dbc,SQLHSTMT* stmt)
{
	*env = SQL_NULL_HANDLE;
	*dbc = SQL_NULL_HANDLE;
	*stmt = SQL_NULL_HANDLE;

	if(SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV,SQL_NULL_HANDLE,env)) == 0)
	{
		return false;
	}

	if(SQL_SUCCEEDED(SQLSetEnvAttr(*env,SQL_ATTR_ODBC_VERSION,(SQLPOINTER)SQL_OV_ODBC3,SQL_IS_INTEGER)) == 0)
	{
		RegisterSqlLog(SQL_HANDLE_ENV,*env,"SetEnvAttr");
		return false;
	}

	if(SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC,*env,dbc)) == 0)
	{
		RegisterSqlLog(SQL_HANDLE_ENV,*env,"AllocDBC");
		return false;
	}

	if(SQL_SUCCEEDED(SQLConnectA(*dbc,(SQLCHAR*)gConnectServerConfig.ConnectServerODBC,SQL_NTS,(SQLCHAR*)gConnectServerConfig.ConnectServerUSER,SQL_NTS,(SQLCHAR*)gConnectServerConfig.ConnectServerPASS,SQL_NTS)) == 0)
	{
		RegisterSqlLog(SQL_HANDLE_DBC,*dbc,"Connect");
		return false;
	}

	if(SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT,*dbc,stmt)) == 0)
	{
		RegisterSqlLog(SQL_HANDLE_DBC,*dbc,"AllocSTMT");
		return false;
	}

	return true;
}

static void RegisterSqlClose(SQLHENV env,SQLHDBC dbc,SQLHSTMT stmt)
{
	if(stmt != SQL_NULL_HANDLE)
	{
		SQLFreeHandle(SQL_HANDLE_STMT,stmt);
	}

	if(dbc != SQL_NULL_HANDLE)
	{
		SQLDisconnect(dbc);
		SQLFreeHandle(SQL_HANDLE_DBC,dbc);
	}

	if(env != SQL_NULL_HANDLE)
	{
		SQLFreeHandle(SQL_HANDLE_ENV,env);
	}
}

static bool RegisterSqlExec(SQLHSTMT stmt,const char* query,const char* context)
{
	SQLFreeStmt(stmt,SQL_CLOSE);

	if(SQL_SUCCEEDED(SQLExecDirectA(stmt,(SQLCHAR*)query,SQL_NTS)) == 0)
	{
		RegisterSqlLog(SQL_HANDLE_STMT,stmt,context);
		return false;
	}

	return true;
}

void CCRegisterAccountRecv(PMSG_REGISTER_ACCOUNT_RECV* lpMsg,int index)
{
	BYTE result = 4;

	if(gConnectServerConfig.RegisterIngameEnable == 0)
	{
		CCRegisterAccountResultSend(index,result);
		return;
	}

	DWORD delay = gConnectServerConfig.RegisterIngamePacketTime*1000;

	if(delay > 0 && gClientManager[index].m_RegisterPacketTime != 0 && (GetTickCount()-gClientManager[index].m_RegisterPacketTime) < delay)
	{
		CCRegisterAccountResultSend(index,result);
		return;
	}

	gClientManager[index].m_RegisterPacketTime = GetTickCount();

	char account[11] = {0};
	char password[11] = {0};
	char personalCode[14] = {0};
	char email[51] = {0};

	RegisterCopyString(account,sizeof(account),lpMsg->account,sizeof(lpMsg->account),true);
	RegisterCopyString(password,sizeof(password),lpMsg->password,sizeof(lpMsg->password),true);
	RegisterCopyString(personalCode,sizeof(personalCode),lpMsg->PersonalCode,sizeof(lpMsg->PersonalCode),true);
	RegisterCopyString(email,sizeof(email),lpMsg->Email,sizeof(lpMsg->Email),false);

	if(RegisterIsTextSafe(account,4,10) == 0 || RegisterIsTextSafe(password,4,10) == 0 || RegisterIsEmailValid(email) == 0)
	{
		CCRegisterAccountResultSend(index,3);
		return;
	}

	if(RegisterIsTextSafe(personalCode,4,13) == 0)
	{
		CCRegisterAccountResultSend(index,2);
		return;
	}

	if(gConnectServerConfig.MD5Encryption != 0)
	{
		LogAdd(LOG_RED,"[RegisterIngame] MD5Encryption=1 is not supported by ConnectServer registration");
		CCRegisterAccountResultSend(index,result);
		return;
	}

	SQLHENV env;
	SQLHDBC dbc;
	SQLHSTMT stmt;

	if(RegisterSqlOpen(&env,&dbc,&stmt) == 0)
	{
		RegisterSqlClose(env,dbc,stmt);
		CCRegisterAccountResultSend(index,result);
		return;
	}

	char query[2048];

	sprintf_s(query,sizeof(query),"SELECT memb___id FROM MEMB_INFO WHERE memb___id='%s' COLLATE Latin1_General_BIN",account);

	if(RegisterSqlExec(stmt,query,"SelectAccount") == 0)
	{
		RegisterSqlClose(env,dbc,stmt);
		CCRegisterAccountResultSend(index,result);
		return;
	}

	SQLRETURN fetch = SQLFetch(stmt);

	if(fetch != SQL_NO_DATA)
	{
		RegisterSqlClose(env,dbc,stmt);
		CCRegisterAccountResultSend(index,0);
		return;
	}

	sprintf_s(query,sizeof(query),"INSERT INTO MEMB_INFO (memb___id,memb__pwd,memb_name,sno__numb,post_code,addr_info,addr_deta,tel__numb,phon_numb,mail_addr,fpas_ques,fpas_answ,job__code,appl_days,modi_days,out__days,true_days,mail_chek,bloc_code,ctl1_code,AccountLevel,AccountExpireDate,Lock,Bloc_Expire,ChaosPoints,BlessPoints,SoulPoints,LifePoints,CreationPoints,GuardianPoints,GemstonePoints,HarmonyPoints,LRefiningPoints,HRefiningPoints) VALUES ('%s','%s','%s','%s','','','','','','%s','','','1',GETDATE(),GETDATE(),GETDATE(),GETDATE(),'1','0','0',0,GETDATE(),0,GETDATE(),0,0,0,0,0,0,0,0,0,0)",account,password,account,personalCode,email);

	if(RegisterSqlExec(stmt,query,"InsertAccount") == 0)
	{
		RegisterSqlClose(env,dbc,stmt);
		CCRegisterAccountResultSend(index,result);
		return;
	}

	RegisterSqlClose(env,dbc,stmt);

	if(gConnectServerConfig.RegisterIngameShowLog != 0)
	{
		LogAdd(LOG_GREEN,"[RegisterIngame] Account created (Account: %s, IpAddress: %s)",account,gClientManager[index].m_IpAddr);
	}

	CCRegisterAccountResultSend(index,1);
}

void CCRegisterAccountResultSend(int index,BYTE result)
{
	PMSG_REGISTER_ACCOUNT_SEND pMsg;

	pMsg.header.set(0xF1,0x12,sizeof(pMsg));

	pMsg.result = result;

	gSocketManager.DataSend(index,(BYTE*)&pMsg,pMsg.header.size);
}

void CCServerListRecv(PMSG_SERVER_LIST_RECV* lpMsg,int index) // OK
{
	BYTE send[2048];

	PMSG_SERVER_LIST_SEND pMsg;

	pMsg.header.set(0xF4,0x06,0);

	int size = sizeof(pMsg);

	int count = gServerList.GenerateServerList(send,&size);

	pMsg.count[0] = SET_NUMBERHB(count);

	pMsg.count[1] = SET_NUMBERLB(count);

	pMsg.header.size[0] = SET_NUMBERHB(size);

	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send,&pMsg,sizeof(pMsg));

	gSocketManager.DataSend(index,send,size);
}

void CCServerInitSend(int index,int result) // OK
{
	PMSG_SERVER_INIT_SEND pMsg;

	pMsg.header.set(0x00,sizeof(pMsg));

	pMsg.result = result;

	gSocketManager.DataSend(index,(BYTE*)&pMsg,pMsg.header.size);
}
