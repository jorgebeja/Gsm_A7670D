#ifndef TCPIP_CLIENT_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			TCPIP_Client.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		10 mars 2015
* 	Derniere modification:	
*
*****************************************************************************/


// type d'objet
#define				OBJET_RIEN						0

#define				OBJET_CIRED_GATEWAY_ENOCEAN		10
#define				OBJET_CIRED_GATEWAY_GSM			11
#define				OBJET_CIRED_SERVEUR				12

#define				OBJET_WATTLET_WEB				20


// commande TCPIP CLIENT
#define				TCPIP_CLIENT_CMD_AUCUNE							0x0000

#define				TCPIP_CLIENT_CMD_SERVEUR_LINUX					0x0001
#define				TCPIP_CLIENT_CMD_SERVEUR_LINUX_MAJ_IP			0x0001
#define				TCPIP_CLIENT_CMD_SERVEUR_LINUX_ALERTE_MAIL		0x0002

#define				TCPIP_CLIENT_CMD_WATTLET						0x0010
#define				TCPIP_CLIENT_CMD_WATTLET_WRIO					0x0010

typedef enum 
{
	SM_HOME = 0,
	SM_SOCKET_OBTAINED,
	SM_PROCESS_RESPONSE,
	SM_DISCONNECT,
	SM_DONE
}STATE;


#define		TCPIP_CLIENT_FILE_NUM		1
#define		TCPIP_CLIENT_NUM			8

#define		TCPIP_CLIENT_CMD_NUM		4
#define		TCPIP_CLIENT_ARGUMENT_NUM	8
typedef struct
{
	WORD	type;
	char 	serverName[32];
	char	nom[32];
	char	login[16];
	char	password[16];
	
	WORD	port;
	
	//
	int		cmd[TCPIP_CLIENT_CMD_NUM];
	int		argument[TCPIP_CLIENT_CMD_NUM][TCPIP_CLIENT_ARGUMENT_NUM];	
}TCPIP_CLIENT;
extern	TCPIP_CLIENT		tcpipClient[TCPIP_CLIENT_NUM];

typedef struct
{
	char		remoteURL[512];
	
	BYTE		vBuffer[128];
	DWORD		Timer;
	TCP_SOCKET	MySocket;	
	int			filePtr;
	
	BOOL		utilise;
	
	STATE		state;
	
}TCPIP_CLIENT_FILE;
extern	TCPIP_CLIENT_FILE	tcpipClientFile[TCPIP_CLIENT_FILE_NUM];

extern	char				tcpipClient_http_Ptr;


/*****************************************************************************
*
*	Processus TCPIP Client
*
*****************************************************************************/	
void TCPClient_Process();


/*****************************************************************************
*
*	Preparation commande TCPIP Client
*
*****************************************************************************/	
void TCPClient_PrepareCmd();
void TCPClient_PrepareCmd_ServeurLinux();	
void TCPClient_PrepareCmd_ServeurLinux();	
void TCPClient_PrepareCmd_Wattlet();
#endif
