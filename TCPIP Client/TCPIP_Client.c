/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			TCPIP_Client.c
*	Fichier dépendant:		Alim.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		10 mars 2015
* 	Derniere modification:	
*
*
*****************************************************************************/

#include	"Main.h"

/*****************************************************************************
*
*
*
*****************************************************************************/


/*****************************************************************************
*
*
*
*****************************************************************************/

TCPIP_CLIENT_FILE	tcpipClientFile[TCPIP_CLIENT_FILE_NUM];
TCPIP_CLIENT		tcpipClient[TCPIP_CLIENT_NUM];

char				tcpipClientBuffer[10][32];

int					tcpipClientPtr, tcpipClientFilePtr, tcpipClientCmdPtr;

char				tcpipClient_http_Ptr = 1;

/*****************************************************************************
*
*	Processus TCPIP Client
*
*****************************************************************************/	
void TCPClient_Process()
{
	BYTE 				i, j;
	WORD				w;
	int					ptr;
	
	// preparation de la commande	
	TCPClient_PrepareCmd();
						
	for(ptr=0 ; ptr<TCPIP_CLIENT_FILE_NUM ; ptr++)
	{
		if(tcpipClientFile[ptr].utilise)
		{
			switch(tcpipClientFile[ptr].state)
			{
				case SM_HOME:
				

					// Connect a socket to the remote TCP server
					j = tcpipClientFile[ptr].filePtr;
					
					tcpipClientFile[ptr].MySocket = TCPOpen((DWORD)&tcpipClient[j].serverName[0], TCP_OPEN_RAM_HOST, tcpipClient[j].port, TCP_PURPOSE_GENERIC_TCP_CLIENT);
					
					// Abort operation if no TCP socket of type TCP_PURPOSE_GENERIC_TCP_CLIENT is available
					// If this ever happens, you need to go add one to TCPIPConfig.h
					if(tcpipClientFile[ptr].MySocket == INVALID_SOCKET)
						break;
					tcpipClientFile[ptr].state++;
					tcpipClientFile[ptr].Timer = TickGet();
					break;
		
				case SM_SOCKET_OBTAINED:
				
					// Connect a socket to the remote TCP server
					j = tcpipClientFile[ptr].filePtr;
									
	                // Wait for the remote server to accept our connection request
					if(!TCPIsConnected(tcpipClientFile[ptr].MySocket))
					{
						// Time out if too much time is spent in this state
						if(TickGet()-tcpipClientFile[ptr].Timer > 4*TICK_SECOND)
						{
							// Close the socket so it can be used by other modules
							TCPDisconnect(tcpipClientFile[ptr].MySocket);
							tcpipClientFile[ptr].state = SM_DISCONNECT;
						}
						break;
					}
		
					tcpipClientFile[ptr].Timer = TickGet();
		
					// Make certain the socket can be written to
					if(TCPIsPutReady(tcpipClientFile[ptr].MySocket) < 125u)
						break;
					
					// Place the application protocol data into the transmit buffer.  For this example, we are connected to an HTTP server, so we'll send an HTTP GET request.
					TCPPutROMString(tcpipClientFile[ptr].MySocket, (ROM BYTE*)"GET ");
					
			
					TCPPutROMString(tcpipClientFile[ptr].MySocket, tcpipClientFile[ptr].remoteURL);
					TCPPutROMString(tcpipClientFile[ptr].MySocket, (ROM BYTE*)" HTTP/1.0\r\nHost: ");
					TCPPutString(tcpipClientFile[ptr].MySocket, tcpipClient[j].serverName);
					TCPPutROMString(tcpipClientFile[ptr].MySocket, (ROM BYTE*)"\r\nConnection: close\r\n\r\n");
		
					// Send the packet
					TCPFlush(tcpipClientFile[ptr].MySocket);
					tcpipClientFile[ptr].state++;
					break;
		
				case SM_PROCESS_RESPONSE:
					// Check to see if the remote node has disconnected from us or sent us any application data
					// If application data is available, write it to the UART
					if(!TCPIsConnected(tcpipClientFile[ptr].MySocket))
					{
						tcpipClientFile[ptr].state = SM_DISCONNECT;
						// Do not break;  We might still have data in the TCP RX FIFO waiting for us
					}
			
					// Get count of RX bytes waiting
					w = TCPIsGetReady(tcpipClientFile[ptr].MySocket);	
			
					// Obtian and print the server reply
					i = sizeof(tcpipClientFile[ptr].vBuffer)-1;
					tcpipClientFile[ptr].vBuffer[i] = '\0';
					while(w)
					{
						if(w < i)
						{
							i = w;
							tcpipClientFile[ptr].vBuffer[i] = '\0';
						}
						w -= TCPGetArray(tcpipClientFile[ptr].MySocket, tcpipClientFile[ptr].vBuffer, i);
						#if defined(STACK_USE_UART)
						putsUART((char*)tcpipClientFile[ptr].vBuffer);
						#endif
						
						// putsUART is a blocking call which will slow down the rest of the stack 
						// if we shovel the whole TCP RX FIFO into the serial port all at once.  
						// Therefore, let's break out after only one chunk most of the time.  The 
						// only exception is when the remote node disconncets from us and we need to 
						// use up all the data before changing states.
						if(tcpipClientFile[ptr].state == SM_PROCESS_RESPONSE)
							break;
					}
			
					break;
			
				case SM_DISCONNECT:
					// Close the socket so it can be used by other modules
					// For this application, we wish to stay connected, but this state will still get entered if the remote server decides to disconnect
					TCPDisconnect(tcpipClientFile[ptr].MySocket);
					tcpipClientFile[ptr].MySocket = INVALID_SOCKET;
					tcpipClientFile[ptr].state = SM_DONE;
					break;
			
				case SM_DONE:
					tcpipClientFile[ptr].utilise = FALSE;
					
					break;
			}
		}
	}
}


/*****************************************************************************
*
*	Preparation commande TCPIP Client
*
*****************************************************************************/	
void TCPClient_PrepareCmd()
{
	int		i, j, k, l;

	
	

	for(j=0 ; j<TCPIP_CLIENT_NUM ; j++)
	{
		for(i=0 ; i<TCPIP_CLIENT_CMD_NUM ; i++)
		{

			// charche une file de libre
			k = -1;
			for(l=0 ; l<TCPIP_CLIENT_FILE_NUM ; l++)
			{

				if(!tcpipClientFile[l].utilise)
				{
					k = l;
					break;
					
				}
			}
			if(k != -1)
			{
				tcpipClientPtr = i;
				tcpipClientFilePtr = k;
				tcpipClientCmdPtr = j;
				switch(tcpipClient[j].cmd[i])
				{
					case TCPIP_CLIENT_CMD_SERVEUR_LINUX:
					case TCPIP_CLIENT_CMD_SERVEUR_LINUX_ALERTE_MAIL:
						TCPClient_PrepareCmd_ServeurLinux();
					break;
					
					case TCPIP_CLIENT_CMD_WATTLET_WRIO:
						TCPClient_PrepareCmd_Wattlet();
					break;
				}
			}
		}	
	}

} 

/*****************************************************************************
*
*	Preparation cmd serveur linux
*
*****************************************************************************/	
void TCPClient_PrepareCmd_ServeurLinux()
{
	int		i, j, k;
	
	i = tcpipClientPtr;
	j = tcpipClientCmdPtr;
	k = tcpipClientFilePtr;
	switch(tcpipClient[j].cmd[i])
	{
		// commande serveur linux
		case TCPIP_CLIENT_CMD_SERVEUR_LINUX_MAJ_IP :
		{
			sprintf(tcpipClientFile[k].remoteURL, "/objetConnect?cmd=update&ip=%i.%i.%i.%i&port=%i", AppConfig.MyIPAddr.v[0], AppConfig.MyIPAddr.v[1], AppConfig.MyIPAddr.v[2], AppConfig.MyIPAddr.v[3], tcpipPortRedirect);

			// init le client
			tcpipClientFile[k].state = SM_HOME;
			tcpipClientFile[k].filePtr = j;
			tcpipClientFile[k].MySocket = INVALID_SOCKET;
	
			// on le signal utilisé
			tcpipClientFile[k].utilise = TRUE;
					
			tcpipClient[j].cmd[i] = TCPIP_CLIENT_CMD_AUCUNE;			
		}
		break;
		
		
		case TCPIP_CLIENT_CMD_SERVEUR_LINUX_ALERTE_MAIL:
		{
			// arguments
			// commande envois de mail
			cired_encrypte(&ciredCtx, tcpipClientBuffer[0], "cmd");
			cired_encrypte(&ciredCtx, tcpipClientBuffer[1], "mailAlerte");
		
			// numéro du mail
			cired_encrypte(&ciredCtx, tcpipClientBuffer[2], "ptr");
			sprintf(tcpipClientBuffer[4], "%i", tcpipClient[j].argument[i][0]);
			cired_encrypte(&ciredCtx, tcpipClientBuffer[3], tcpipClientBuffer[4]);
			
			//	nom du script
			sprintf(tcpipClientFile[k].remoteURL, "/alerteEmail?%s=%s&%s=%s", tcpipClientBuffer[0], tcpipClientBuffer[1], tcpipClientBuffer[2], tcpipClientBuffer[3]);			
		
			// init le client
			tcpipClientFile[k].state = SM_HOME;
			tcpipClientFile[k].filePtr = j;
			tcpipClientFile[k].MySocket = INVALID_SOCKET;
				
			// on le signal utilisé
			tcpipClientFile[k].utilise = TRUE;	
			
			tcpipClient[j].cmd[i] = TCPIP_CLIENT_CMD_AUCUNE;					
		}
		break;
	}
}

/*****************************************************************************
*
*	Preparation cmd wattlet
*
*****************************************************************************/	
void TCPClient_PrepareCmd_Wattlet()
{
	int		i, j, k;
	
	i = tcpipClientPtr;
	j = tcpipClientCmdPtr;
	k = tcpipClientFilePtr;
	switch(tcpipClient[j].cmd[i])
	{
		// commande serveur linux
		case TCPIP_CLIENT_CMD_WATTLET_WRIO :
		{
			sprintf(tcpipClientFile[k].remoteURL, "/%02i%02i%02i%02i/wrio/%02X", tcpipClient[j].argument[i][0], tcpipClient[j].argument[i][1], tcpipClient[j].argument[i][2], tcpipClient[j].argument[i][3], tcpipClient[j].argument[i][4]);

			// init le client
			tcpipClientFile[k].state = SM_HOME;
			tcpipClientFile[k].filePtr = j;
			tcpipClientFile[k].MySocket = INVALID_SOCKET;
	
			// on le signal utilisé
			tcpipClientFile[k].utilise = TRUE;
					
			tcpipClient[j].cmd[i] = TCPIP_CLIENT_CMD_AUCUNE;			
		}
		break;
	}
}

