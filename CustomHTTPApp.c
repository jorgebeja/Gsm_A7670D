/*********************************************************************
 *
 *  Application to Demo HTTP2 Server
 *  Support for HTTP2 module in Microchip TCP/IP Stack
 *	 -Implements the application 
 *	 -Reference: RFC 1002
 *
 *********************************************************************
 * FileName:        CustomHTTPApp.c
 * Dependencies:    TCP/IP stack
 * Processor:       PIC18, PIC24F, PIC24H, dsPIC30F, dsPIC33F, PIC32
 * Compiler:        Microchip C32 v1.05 or higher
 *					Microchip C30 v3.12 or higher
 *					Microchip C18 v3.30 or higher
 *					HI-TECH PICC-18 PRO 9.63PL2 or higher
 * Company:         Microchip Technology, Inc.
 *
 * Software License Agreement
 *
 * Copyright (C) 2002-2010 Microchip Technology Inc.  All rights
 * reserved.
 *
 * Microchip licenses to you the right to use, modify, copy, and
 * distribute:
 * (i)  the Software when embedded on a Microchip microcontroller or
 *      digital signal controller product ("Device") which is
 *      integrated into Licensee's product; or
 * (ii) ONLY the Software driver source files ENC28J60.c, ENC28J60.h,
 *		ENCX24J600.c and ENCX24J600.h ported to a non-Microchip device
 *		used in conjunction with a Microchip ethernet controller for
 *		the sole purpose of interfacing with the ethernet controller.
 *
 * You should refer to the license agreement accompanying this
 * Software for additional information regarding your rights and
 * obligations.
 *
 * THE SOFTWARE AND DOCUMENTATION ARE PROVIDED "AS IS" WITHOUT
 * WARRANTY OF ANY KIND, EITHER EXPRESS OR IMPLIED, INCLUDING WITHOUT
 * LIMITATION, ANY WARRANTY OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT SHALL
 * MICROCHIP BE LIABLE FOR ANY INCIDENTAL, SPECIAL, INDIRECT OR
 * CONSEQUENTIAL DAMAGES, LOST PROFITS OR LOST DATA, COST OF
 * PROCUREMENT OF SUBSTITUTE GOODS, TECHNOLOGY OR SERVICES, ANY CLAIMS
 * BY THIRD PARTIES (INCLUDING BUT NOT LIMITED TO ANY DEFENSE
 * THEREOF), ANY CLAIMS FOR INDEMNITY OR CONTRIBUTION, OR OTHER
 * SIMILAR COSTS, WHETHER ASSERTED ON THE BASIS OF CONTRACT, TORT
 * (INCLUDING NEGLIGENCE), BREACH OF WARRANTY, OR OTHERWISE.
 *
 *
 * Author               Date    Comment
 *~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * Elliott Wood     	6/18/07	Original
 ********************************************************************/
#define __CUSTOMHTTPAPP_C

#include "Main.h"
#include "TCPIPConfig.h"

#if defined(STACK_USE_HTTP2_SERVER)

#include "TCPIP Stack/TCPIP.h"

char   HTTP_string[1024];
		
extern HTTP_CONN curHTTP;
extern HTTP_STUB httpStubs[MAX_HTTP_CONNECTIONS];
extern BYTE curHTTPID;

/*****************************************************************************
  Function:
	BYTE HTTPNeedsAuth(BYTE* cFile)
	
  Internal:
  	See documentation in the TCP/IP Stack API or HTTP2.h for details.
  ***************************************************************************/
#if defined(HTTP_USE_AUTHENTICATION)
BYTE HTTPNeedsAuth(BYTE* cFile)
{
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"index.htm", 9) == 0)
		return 0x00;		// Authentication will be needed later
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"config.htm", 10) == 0)
		return 0x00;		// Authentication will be needed later
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"admin.htm", 9) == 0)
		return 0x00;		// Authentication will be needed later
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"requete.xml", 11) == 0)
		return 0x00;		// Authentication will be needed later
		
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"images", 6) == 0)
		return 0x00;		// Authentication will be needed later
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"misc", 4) == 0)
		return 0x00;		// Authentication will be needed later
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"script", 6) == 0)
		return 0x00;		// Authentication will be needed later	
	// demande d'authentification à l'arrivé sur le serveur
	if(memcmppgm2ram(cFile, (ROM void*)"style", 5) == 0)
		return 0x00;		// Authentication will be needed later						
	return 0x80;
}
#endif

/*****************************************************************************
  Function:
	BYTE HTTPCheckAuth(BYTE* cUser, BYTE* cPass)
	
  Internal:
  	See documentation in the TCP/IP Stack API or HTTP2.h for details.
  ***************************************************************************/
#if defined(HTTP_USE_AUTHENTICATION)
BYTE HTTPCheckAuth(BYTE* cUser, BYTE* cPass)
{
	if(strcmppgm2ram((char *)cUser,(ROM char *)adminConfig.login) == 0
		&& strcmppgm2ram((char *)cPass, (ROM char *)adminConfig.password) == 0)
		return 0x80;		// We accept this combination
	
	// You can add additional user/pass combos here.
	// If you return specific "realm" values above, you can base this 
	//   decision on what specific file or folder is being accessed.
	// You could return different values (0x80 to 0xff) to indicate 
	//   various users or groups, and base future processing decisions
	//   in HTTPExecuteGet/Post or HTTPPrint callbacks on this value.
	
	return 0x00;			// Provided user/pass is invalid
}
#endif


/*********************************************************************
 * Function:        HTTP_IO_RESULT HTTPExecuteGet(void)
 *
 * PreCondition:    curHTTP is loaded
 *
 * Input:           None
 *
 * Output:          HTTP_IO_DONE on success
 *					HTTP_IO_WAITING if waiting for asynchronous process
 *
 * Side Effects:    None
 *
 * Overview:        This function is called if data was read from the
 *					HTTP request from either the GET arguments, or
 *					any cookies sent.  curHTTP.data contains
 *					sequential pairs of strings representing the
 *					data received.  Any required authentication has 
 *					already been validated.
 *
 * Note:            Custom implementation for WebVend Application
 ********************************************************************/
HTTP_REQUETE	http_Requete;
 
void HTTPGetROMArgDecrypte(char* data);
 
HTTP_IO_RESULT HTTPExecuteGet(void)
{
	BYTE 	*ptr;
	BYTE 	filename[20];
	
	int		i, j, k, l;
		
	char	dataTemp[HTTP_MAX_DATA_LEN];
		
	char	paramC[1024];
	char	param[1024];
	
	// Load the file name
	// Make sure BYTE filename[] above is large enough for your longest name
	MPFSGetFilename(curHTTP.file, filename, 20);

	if(!memcmppgm2ram(filename, "agenda.htm", strlen("agenda.htm")))	
	{
		// pointeur d'agenda ?
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		i = atoi((char*)ptr);
		if(i > 0 && i < AGENDA_NUM + 1)	
			Agenda_http_Ptr = i;
		else
		{
			strcpypgm2ram((char*)curHTTP.data, "agenda.htm?ptr=1");
			curHTTP.httpStatus = HTTP_REDIRECT;	
		}
		

	}
	if(!memcmppgm2ram(filename, "alertes.htm", strlen("alertes.htm")))	
	{
		// pointeur d'alertes ?
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		i = atoi((char*)ptr);
		
		j = ALERTE_NUM;
		if(i > 0 && i <= ALERTE_NUM)	
			Alerte_http_Ptr = i;
		else
		{
			strcpypgm2ram((char*)curHTTP.data, "alertes.htm?ptr=1");
			curHTTP.httpStatus = HTTP_REDIRECT;	
		}
	


	}
	if(!memcmppgm2ram(filename, "objets.htm", strlen("objets.htm")))	
	{
		// pointeur d'alertes ?
		ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"ptr");
		i = atoi((char*)ptr);
		
		if(i > 0 && i <= TCPIP_CLIENT_NUM)	
			tcpipClient_http_Ptr = i;
		else
		{
			strcpypgm2ram((char*)curHTTP.data, "objets.htm?ptr=1");
			curHTTP.httpStatus = HTTP_REDIRECT;	
		}
	}
		
	if(!memcmppgm2ram(filename, "requete.xml", 11))	
	{
		
		///////////////////////////////////////////////////////////
		// si il y a un cryptage
		if(ciredCtx.mode > 0)
		{
			for(i=0 ; i<HTTP_MAX_DATA_LEN ; i++)
			{	
				dataTemp[i] = curHTTP.data[i];
				curHTTP.data[i] = 0x00;
			}
			j = k = 0;
			for(i=0 ; i<HTTP_MAX_DATA_LEN ; i++)	
			{
				if(dataTemp[i] == 0x00 && paramC[0] != 0x00)
				{
					// decrypte la donnée
					if(cired_decrypte(&ciredCtx, paramC, param))
					{
						// la rajoute dans le buffer 'Get'
						l = strlen(param);
						for(j=0 ; j<l ; j++)
							curHTTP.data[k++] = param[j];	
						curHTTP.data[k++] = 0x00;
					}
					else
						Nop();
					// vide le buffer de donnée cryptées (sécurité)
					l = strlen(paramC);
					for(j=0 ; j<l ; j++)
						paramC[j] = 0x00;
					j = 0;
				}
				else
				{
					paramC[j++] = dataTemp[i];
					paramC[j] = 0x00;
				}
			}
		}
		// Fin de de cryptage
		///////////////////////////////////////////////////////////		
			
		http_Requete.ciredKey = TRUE;
		if(!http_Requete.utilise)
		{	
			http_Requete.utilise = TRUE;				

			// on recupere la type de requete
			ptr = HTTPGetROMArg(curHTTP.data, (ROM BYTE *)"type");
			sprintf((char*)http_Requete.type, (char*)ptr);
			if(!strcmp(http_Requete.type, "sortie"))
				HTTPExecuteGet_Requete_Sortie();
			else if(!strcmp(http_Requete.type, "entree"))
				HTTPExecuteGet_Requete_Entree();
			else if(!strcmp(http_Requete.type, "dmx"))
				HTTPExecuteGet_Requete_Dmx();
			else if(!strcmp(http_Requete.type, "gateway"))
				HTTPExecuteGet_Requete_GateWay();								
			else if(!strcmp(http_Requete.type, "systeme"))
				HTTPExecuteGet_Requete_Systeme(); 
			else if(!strcmp(http_Requete.type, "gsm"))
				HTTPExecuteGet_Requete_Gsm(); 
			else if(!strcmp(http_Requete.type, "ir"))
				HTTPExecuteGet_Requete_IR(); 

			else
				sprintf(http_Requete.reponse, "<reponse>CIRED_ERREUR_%i</reponse>", CODE_REQ_INVALIDE);
								
		}	
			
	}
		
	return HTTP_IO_DONE;
}


void HTTPGetROMArgDecrypte(char* data)
{

	

}

#if defined(HTTP_USE_POST)

/*********************************************************************
 * Function:        HTTP_IO_RESULT HTTPExecutePost(void)
 *
 * PreCondition:    curHTTP is loaded
 *
 * Input:           None
 *
 * Output:          HTTP_IO_DONE on success
 *					HTTP_IO_NEED_DATA if more data is requested
 *					HTTP_IO_WAITING if waiting for asynchronous process
 *
 * Side Effects:    None
 *
 * Overview:        This function is called if the request method was
 *					POST.  It is called after HTTPExecuteGet and 
 *					after any required authentication has been validated.
 *
 * Note:            Custom implementation for WebVend Application
 ********************************************************************/
 
HTTP_IO_RESULT HTTPPostConfig(void);
HTTP_IO_RESULT HTTPPostAdminLogin(void);
HTTP_IO_RESULT HTTPPostAgenda(void);
HTTP_IO_RESULT HTTPPostAlertes(void);
HTTP_IO_RESULT HTTPPostObjets(void);
HTTP_IO_RESULT HTTPPostZoneChange(void);

HTTP_IO_RESULT HTTPExecutePost(void)
{

	
	// Resolve which function to use and pass along
	BYTE filename[20];
	
	
	// test si les droits d'administration sont activées
	if(adminConfig.droitsEcriture == ADMIN_DROITS_ON || adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT)
	{
		// chargement du fichier
		MPFSGetFilename(curHTTP.file, filename, sizeof(filename));
			
		// formulaire de configuration serveur
		if(!memcmppgm2ram(filename, "config.htm", strlen("config.htm")))
			return HTTPPostConfig();
		// formulaire de changement login de pass d'accs
		if(!memcmppgm2ram(filename, "admin.htm", strlen("admin.htm")))
			return HTTPPostAdminLogin();
		// formulaire de changement info d'un agenda
		if(!memcmppgm2ram(filename, "agenda.htm", strlen("agenda.htm")))
			return HTTPPostAgenda();
		// formulaire de changement info d'une alerte
		if(!memcmppgm2ram(filename, "objets.htm", strlen("objets.htm")))
			return HTTPPostObjets();
		// formulaire de changement info d'une alerte
		if(!memcmppgm2ram(filename, "alertes.htm", strlen("alertes.htm")))
			return HTTPPostAlertes();
		// formulaire de changement info d'une alerte
		if(!memcmppgm2ram(filename, "index.htm", strlen("index.htm")))
			return HTTPPostZoneChange();
	}		
	return HTTP_IO_DONE;
}
/*********************************************************************
* 	formulaire changement de zone (adrhI2C)
**********************************************************************/
HTTP_IO_RESULT HTTPPostZoneChange(void)
{
	
	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
			
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 6) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 6, sizeof(curHTTP.data)-6-2) != HTTP_READ_OK)
			goto ConfigFailure;
					
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"num"))
		{
			I2C_AdrH = (atoi((char*)(curHTTP.data+6)-1)*2+I2C_ADRH);
		}
			
	}
	// sauvegarde des infos
	config_Write_I2CAdrH();
		
ConfigFailure:
	
	strcpypgm2ram((char*)curHTTP.data, "index.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;		
		
	return HTTP_IO_DONE;	
}	


/*********************************************************************
* 	formulaire configuration serveur
**********************************************************************/
HTTP_IO_RESULT HTTPPostConfig(void)
{
	
	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
			
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 6) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 6, sizeof(curHTTP.data)-6-2) != HTTP_READ_OK)
			goto ConfigFailure;
					
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"ip"))
		{
			if(!StringToIPAddress(curHTTP.data+6, &AppConfig.MyIPAddr))			
				goto ConfigFailure;
		}
		
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"gw"))
		{
			if(!StringToIPAddress(curHTTP.data+6, &AppConfig.MyGateway))			
				goto ConfigFailure;
		}
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"dns1"))
		{
			if(!StringToIPAddress(curHTTP.data+6, &AppConfig.PrimaryDNSServer))			
				goto ConfigFailure;
		}
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"dns2"))
		{
			if(!StringToIPAddress(curHTTP.data+6, &AppConfig.SecondaryDNSServer))			
				goto ConfigFailure;
		}
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"port"))
		{
			tcpipPortRedirect = atoi((char*)curHTTP.data+6);			
		}				
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"sub"))
		{
			if(!StringToIPAddress(curHTTP.data+6, &AppConfig.MyMask))			
				goto ConfigFailure;
		}
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"nom"))
		{
			sprintf((char*)objetNom, (char*)curHTTP.data+6);
		}
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"pin"))
		{
			sprintf((char*)Gsm_CodePin, (char*)curHTTP.data+6);
		}		
		
			
	}
	// sauvegarde des infos
	config_Write_IP();
	// sauvegarde du nom d'objet connectée
	config_Write_ObjetNom();
	// sauvegarde code pin
	config_Write_pin();
	
	Gsm_Reset_Req = TRUE;
		
ConfigFailure:
	
	strcpypgm2ram((char*)curHTTP.data, "config.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;		
		
	return HTTP_IO_DONE;	
}	

/*********************************************************************
* 	formulaire administration login et pass d'acces
**********************************************************************/
HTTP_IO_RESULT HTTPPostAdminLogin(void)
{

	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
			
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 20) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 20, sizeof(curHTTP.data)-20) != HTTP_READ_OK)
			goto ConfigFailure;
					
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"login"))
		{
			sprintf((char*)adminConfig.login, (char*)curHTTP.data+20);
		}
		
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"password"))
		{
			sprintf((char*)adminConfig.password, (char*)curHTTP.data+20);
		}
		
			
	}
	config_Write_LoginPass();
	
ConfigFailure:
	strcpypgm2ram((char*)curHTTP.data, "admin.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;		
		
	return HTTP_IO_DONE;	
}

/*********************************************************************
* 	formulaire changement information agenda
**********************************************************************/
HTTP_IO_RESULT HTTPPostAgenda(void)
{

	BOOL telNum = FALSE, groupe = FALSE;
	
	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
			
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 20) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 20, sizeof(curHTTP.data)-20) != HTTP_READ_OK)
			goto ConfigFailure;
					
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"tel"))
		{
			// par defaut un agenda est désactivé
			Agenda_http_Activer = FALSE;
			
			sprintf((char*)Agenda_http_Tel, (char*)curHTTP.data+20);
			telNum = TRUE;
		}
		
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupe"))
		{
			Agenda_http_Groupe = atoi((char*)curHTTP.data+20);
			groupe = TRUE;
		}
		
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"activer"))
		{
			if(!strcmppgm2ram((char*)curHTTP.data+20, (ROM char*)"on"))
				Agenda_http_Activer = TRUE;
		}
				
		if(groupe && telNum)
		{
			Agenda_Write_Actif(Agenda_http_Ptr-1, Agenda_http_Activer);
			Agenda_Write(Agenda_http_Ptr-1, Agenda_http_Tel, Agenda_http_Groupe);
		}
			
	}
	
ConfigFailure:
	strcpypgm2ram((char*)curHTTP.data, "agenda.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;			
	return HTTP_IO_DONE;	
}

/*********************************************************************
* 	formulaire changement information des alertes
**********************************************************************/
HTTP_IO_RESULT HTTPPostAlertes(void)
{
	int	 i;
	
	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
			
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 20) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 20, sizeof(curHTTP.data)-20) != HTTP_READ_OK)
			goto ConfigFailure;
					
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeA"))
			Alerte_http_Groupe[0] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeB"))
			Alerte_http_Groupe[1] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeC"))
			Alerte_http_Groupe[2] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeD"))
			Alerte_http_Groupe[3] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeE"))
			Alerte_http_Groupe[4] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeF"))
			Alerte_http_Groupe[5] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeG"))
			Alerte_http_Groupe[6] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeH"))
			Alerte_http_Groupe[7] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeI"))
			Alerte_http_Groupe[8] = atoi((char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"groupeJ"))
			Alerte_http_Groupe[9] = atoi((char*)curHTTP.data+20);
											
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"sms"))
			sprintf((char*)Alerte_http_Sms, (char*)curHTTP.data+20);		
	}
	
	//
	Alerte_SMS_Write(Alerte_http_Ptr-1, Alerte_http_Sms);
	for(i=0 ; i<ALERTE_GROUPE_SIZE ; i++)
		Alerte_GroupeAgenda_Write(Alerte_http_Ptr-1, i, Alerte_http_Groupe[i]);
	
ConfigFailure:
	strcpypgm2ram((char*)curHTTP.data, "alertes.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;		
		
	return HTTP_IO_DONE;	
}


/*********************************************************************
* 	formulaire changement information des objets connectés
**********************************************************************/
HTTP_IO_RESULT HTTPPostObjets(void)
{
	int	 i;
	
	if(curHTTP.byteCount > TCPIsGetReady(sktHTTP) + TCPGetRxFIFOFree(sktHTTP))
		goto ConfigFailure;
	
	// Ensure that all data is waiting to be parsed.  If not, keep waiting for 
	// all of it to arrive.
	if(TCPIsGetReady(sktHTTP) < curHTTP.byteCount)
		return HTTP_IO_NEED_DATA;
		
	i = tcpipClient_http_Ptr - 1;
		
	// Read all browser POST data
	while(curHTTP.byteCount)
	{
		// Read a form field name
		if(HTTPReadPostName(curHTTP.data, 20) != HTTP_READ_OK)
			goto ConfigFailure;
			
		// Read a form field value
		if(HTTPReadPostValue(curHTTP.data + 20, sizeof(curHTTP.data)-20) != HTTP_READ_OK)
			goto ConfigFailure;
		

		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"nom"))
			sprintf(tcpipClient[i].nom, (char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"serverName"))
			sprintf(tcpipClient[i].serverName, (char*)curHTTP.data+20);;
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"port"))
			tcpipClient[i].port = atoi((char*)curHTTP.data+20);						
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"login"))
			sprintf(tcpipClient[i].login, (char*)curHTTP.data+20);	
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"pw"))
			sprintf(tcpipClient[i].password, (char*)curHTTP.data+20);
		if(!strcmppgm2ram((char*)curHTTP.data, (ROM char*)"type"))
			tcpipClient[i].type = atoi((char*)curHTTP.data+20);								
	}
	config_Write_tcpipClient(i);
ConfigFailure:
	strcpypgm2ram((char*)curHTTP.data, "objets.htm");
	curHTTP.httpStatus = HTTP_REDIRECT;		
		
	return HTTP_IO_DONE;	
}

#endif //(use_post)




/*********************************************************************
 * Function:        void HTTPPrint_varname(TCP_SOCKET sktHTTP, 
 *							DWORD callbackPos, BYTE *data)
 *
 * PreCondition:    None
 *
 * Input:           sktHTTP: the TCP socket to which to write
 *					callbackPos: 0 initially
 *						return value of last call for subsequent callbacks
 *					data: this connection's data buffer
 *
 * Output:          0 if output is complete
 *					application-defined otherwise
 *
 * Side Effects:    None
 *
 * Overview:        Outputs a variable to the HTTP client.
 *
 * Note:            Return zero to indicate that this callback function 
 *					has finished writing data to the TCP socket.  A 
 *					non-zero return value indicates that more data 
 *					remains to be written, and this callback should 
 *					be called again when more space is available in 
 *					the TCP TX FIFO.  This non-zero return value will 
 *					be the value of the parameter callbackPos for the 
 *					next call.
 ********************************************************************/

/*////////////////////////////////////////////////////////////////////
/
/								AGENDA
/
////////////////////////////////////////////////////////////////////*/
/*********************************************************************
* 	Retourne la valeur du pointeur d'agenda
**********************************************************************/
void HTTPPrint_agenda_ptr(void)
{
	sprintf(HTTP_string, "%i", Agenda_http_Ptr); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}
/*********************************************************************
* 	Retourne le numéro de téléphone de l'agenda
**********************************************************************/
void HTTPPrint_agenda_tel(void)
{
	int i;
	
	if(Agenda_http_Ptr > 0 && Agenda_http_Ptr < AGENDA_NUM + 1)
	{	
		Agenda_Read_Num(Agenda_http_Ptr-1, HTTP_string);
		if(HTTP_string[0] != -1)
		{
			if(!adminConfig.droitsLecture)
			{
				for(i=0 ; i<strlen(HTTP_string) ; i++)
					HTTP_string[i] = '*';
			}
			TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
		}
	}
		
}
/*********************************************************************
* 	Retourne le groupe de l'agenda
**********************************************************************/
void HTTPPrint_agenda_groupe(void)
{
	if(Agenda_http_Ptr > 0 && Agenda_http_Ptr < AGENDA_NUM + 1)
	{
		int i = Agenda_Read_Groupe(Agenda_http_Ptr-1);
		if(i < 0)
			i = 0;
		sprintf(HTTP_string, "%i", i);
		if(adminConfig.droitsLecture)
			TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
		else
			TCPPutROMString(sktHTTP, (ROM void*)"00");		
		
	}
}
/*********************************************************************
* 	Retourne le sms d'une alerte
**********************************************************************/
void HTTPPrint_agenda_activer()
{
	if(Agenda_http_Ptr > 0 && Agenda_http_Ptr < AGENDA_NUM + 1)
	{	
		int i = Agenda_Read_Actif(Agenda_http_Ptr-1);
		if(i == 1)
			sprintf(HTTP_string, "checked");
		else
			sprintf(HTTP_string, "");
		TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);		
	}
		
}

/*////////////////////////////////////////////////////////////////////
/
/								ALERTES
/
////////////////////////////////////////////////////////////////////*/
/*********************************************************************
* 	Retourne la valeur du pointeur d'alerte
**********************************************************************/
void HTTPPrint_alerte_ptr(void)
{
	sprintf(HTTP_string, "%i", Alerte_http_Ptr); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}
/*********************************************************************
* 	Retourne le sms d'une alerte
**********************************************************************/
void HTTPPrint_alerte_sms(WORD part)
{
	int	i;
	char Buffer[2];
	if(Alerte_http_Ptr > 0 && Alerte_http_Ptr <= ALERTE_NUM)
	{	
		if(Alerte_http_Ptr-1 != ALERTE_SYSTEME_INFO)
		{
			Alerte_SMS_Read(Alerte_http_Ptr-1, HTTP_string);
			if(HTTP_string[0] != -1)
			{
				if(!adminConfig.droitsLecture)
				{
					for(i=0 ; i<strlen(HTTP_string) ; i++)
						HTTP_string[i] = '*';
				}
				
				Buffer[1] = 0;
				for(i=part*42 ; i<part*42+42 ; i++)
				{
					if(i < strlen(HTTP_string))
					{
						Buffer[0] = HTTP_string[i];
						TCPPutROMString(sktHTTP, (ROM void*)Buffer);
						if(Buffer[0] == 0x00)
							return;	
					}
				}	
			}
		}
	}
		
}
/*********************************************************************
* 	Retourne le sms d'une alerte
**********************************************************************/
void HTTPPrint_alerte_groupe(WORD groupe)
{
	if(adminConfig.droitsLecture)
	{
		if(Alerte_http_Ptr > 0 && Alerte_http_Ptr <= ALERTE_NUM)
		{	
			Alerte_http_Groupe[groupe] = Alerte_GroupeAgenda_Read(Alerte_http_Ptr-1, groupe);
			if(Alerte_http_Groupe[groupe] < 0)
				Alerte_http_Groupe[groupe] = 0;
			sprintf(HTTP_string, "%i", Alerte_http_Groupe[groupe]);
			TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
		}
	}
	else
	{

		sprintf(HTTP_string, "00");
		TCPPutROMString(sktHTTP, HTTP_string);			
	}		
}

/*////////////////////////////////////////////////////////////////////
/
/								GSM
/
////////////////////////////////////////////////////////////////////*/
/*********************************************************************
* 	Retourne l'etat du service gsm
**********************************************************************/
void HTTPPrint_gsm_service(WORD verbose)
{
	if(verbose == 0)
	{
		sprintf(HTTP_string, "%i", Gsm_Info_Reseaux_Service);
		TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);	
	}
	else
	{
		if(Gsm_Info_Reseaux_Service)
			TCPPutROMString(sktHTTP, (ROM void*)"oui");
		else
			TCPPutROMString(sktHTTP, (ROM void*)"non");	
	}

}
/*********************************************************************
* 	Retourne l'etat du service gsm
**********************************************************************/
void HTTPPrint_gsm_service_nom()
{
	if(strlen(Gsm_Info_Reseaux_Service_Nom) == 0)
		TCPPutROMString(sktHTTP, " ");		
	else
		TCPPutROMString(sktHTTP, (ROM void*)Gsm_Info_Reseaux_Service_Nom);	

}

/*********************************************************************
* 	Retourne l'etat du reseaux gsm
**********************************************************************/
void HTTPPrint_gsm_reseaux(void)
{
    /* Affichage de la reception du service : 0 barre si pas de reseau
     * ou si la SIM est confirmee absente. La mesure CSQ brute n'est
     * pas une preuve d'enregistrement operateur. */
    if(!Gsm_Info_Reseaux_Service || Gsm_SIM_Etat == GSM_SIM_ABSENTE)
        sprintf(HTTP_string, "%i", 0);
    else
        sprintf(HTTP_string, "%i", Gsm_Info_Reseaux_Signal); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}

/*********************************************************************
* 	Retourne l'etat du reseaux gsm
**********************************************************************/
void HTTPPrint_gsm_error(void)
{
	if(Gsm_Error_Raport_String[0] == 0x00)
		sprintf(HTTP_string, " ");
	else	
		sprintf(HTTP_string, "%s", Gsm_Error_Raport_String); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}


/*********************************************************************
*
*	température GSM
*
**********************************************************************/
void HTTPPrint_gsm_temp(void)
{
	sprintf(HTTP_string, "%.02f", Gsm_Temp_Op); 
	TCPPutROMString(sktHTTP, HTTP_string);

}

/*********************************************************************
 * A7670G - 19/11/2026 : presence SIM obtenue via AT+CPIN?.
 * L affichage barres GSM retourne 0 en absence de service/SIM.
 * L'interface Web n'est pas modifiee :
 *   verbose=0 : "1" si SIM presente (READY/PIN/PUK), sinon "0" ;
 *   verbose!=0 : "oui" si presente, sinon "non".
 * Un etat inconnu (modem inaccessible ou sans reponse) est affiche "non"
 * pour conserver la compatibilite du protocole historique.
 * Aucun acces UART depuis la pile HTTP : valeur memorisee dans Gsm.c.
 *********************************************************************/
void HTTPPrint_gsm_sim(WORD verbose)
{
    BOOL simPresente;
    simPresente = (Gsm_SIM_Etat == GSM_SIM_READY ||
                   Gsm_SIM_Etat == GSM_SIM_PIN ||
                   Gsm_SIM_Etat == GSM_SIM_PUK);

    if(verbose == 0)
    {
        sprintf(HTTP_string, "%i", simPresente ? 1 : 0);
        TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
    }
    else
    {
        if(simPresente)
            TCPPutROMString(sktHTTP, (ROM void*)"oui");
        else
            TCPPutROMString(sktHTTP, (ROM void*)"non");
    }
}
/*********************************************************************
* 	Retourne l'etat du service gsm
**********************************************************************/
void HTTPPrint_gsm_pin_etat(WORD verbose)
{
	if(verbose == 0)
	{
		sprintf(HTTP_string, "%i", Gsm_CodePinError);
		TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);	
	}
	else
	{
		if(Gsm_CodePinError)
			TCPPutROMString(sktHTTP, (ROM void*)"non");
		else
			TCPPutROMString(sktHTTP, (ROM void*)"oui");	
	}

}

/*********************************************************************
*
*	Retourne l'alimentation général
*
**********************************************************************/
void HTTPPrint_alimentation(void)
{
	sprintf(HTTP_string, "%0.2f", Alim12V); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}
/*********************************************************************
*
*	Retourne l'alimentation batterie
*
**********************************************************************/
void HTTPPrint_batterie(void)
{
	if(AlimBat != -1)
		sprintf(HTTP_string, "%0.2f", AlimBat);
	else
		sprintf(HTTP_string, " ");		 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}
void HTTPPrint_batteriePourcentage(void)
{
	double	bat;
	if(AlimBat > 4.4 && AlimBat <= 5)
	{
		bat = (AlimBat*100)/4.4;
		if(bat > 100)
			bat = 100;
		sprintf(HTTP_string, "%0.1f%%", bat); 
	}
	if(AlimBat <= 4.4)
		sprintf(HTTP_string, "0%%"); 
	if(AlimBat > 5)
		sprintf(HTTP_string, " "); 	
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}

/*********************************************************************
*
* 	droits
*
**********************************************************************/
void HTTPPrint_droitsEcriture(void)
{
	if(adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT || adminConfig.droitsEcriture == ADMIN_DROITS_ON)
	{
		if(adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT)
		{
			sprintf(HTTP_string, "%i", adminConfig.droitsEcritureTimeout);			
			TCPPutROMString(sktHTTP, (char*)HTTP_string);
		}
		else
			TCPPutROMString(sktHTTP, (char*)"1");
	}
	else
		TCPPutROMString(sktHTTP, (char*)"0");
}

void HTTPPrint_droitsLecture(void)
{
	if(adminConfig.droitsLecture)
		TCPPutROMString(sktHTTP, (char*)"1");
	else
		TCPPutROMString(sktHTTP, (char*)"0");
}

/*********************************************************************
*
*	Retourne la version tcp ip de la stack
*
**********************************************************************/
void HTTPPrint_stack_tcpip_version(void)
{
	TCPPutROMString(sktHTTP, (ROM void*)TCPIP_STACK_VERSION);
}

/*********************************************************************
*
*	Retourne la date de programmation 
*
**********************************************************************/
void HTTPPrint_prog_date(void)
{
	TCPPutROMString(sktHTTP, (ROM void*)__DATE__" "__TIME__);
}

/*********************************************************************
*
*	Configuration Serveur	
*
**********************************************************************/

void HTTPPrint_network_mac()
{
	int	 i;	
	for(i = 0; i < 6u; i++)
	{
		if(i)
			TCPPut(sktHTTP, ':');
		TCPPut(sktHTTP, btohexa_high(AppConfig.MyMACAddr.v[i]));
		TCPPut(sktHTTP, btohexa_low(AppConfig.MyMACAddr.v[i]));
	}
}

void HTTPPrint_network_ip()
{
	sprintf(HTTP_string, "%i.%i.%i.%i", AppConfig.MyIPAddr.v[0], AppConfig.MyIPAddr.v[1], AppConfig.MyIPAddr.v[2], AppConfig.MyIPAddr.v[3]);
	TCPPutROMString(sktHTTP, (ROM BYTE*)HTTP_string);
}

void HTTPPrint_network_gateway()
{
	sprintf(HTTP_string, "%i.%i.%i.%i", AppConfig.MyGateway.v[0], AppConfig.MyGateway.v[1], AppConfig.MyGateway.v[2], AppConfig.MyGateway.v[3]);
	TCPPutROMString(sktHTTP, (ROM BYTE*)HTTP_string);
}

void HTTPPrint_network_dns1()
{
	sprintf(HTTP_string, "%i.%i.%i.%i", AppConfig.PrimaryDNSServer.v[0], AppConfig.PrimaryDNSServer.v[1], AppConfig.PrimaryDNSServer.v[2], AppConfig.PrimaryDNSServer.v[3]);
	TCPPutROMString(sktHTTP, (ROM BYTE*)HTTP_string);
}


void HTTPPrint_network_dns2()
{
	sprintf(HTTP_string, "%i.%i.%i.%i", AppConfig.SecondaryDNSServer.v[0], AppConfig.SecondaryDNSServer.v[1], AppConfig.SecondaryDNSServer.v[2], AppConfig.SecondaryDNSServer.v[3]);
	TCPPutROMString(sktHTTP, (ROM BYTE*)HTTP_string);
}


void HTTPPrint_network_subnet()
{
	sprintf(HTTP_string, "%i.%i.%i.%i", AppConfig.MyMask.v[0], AppConfig.MyMask.v[1], AppConfig.MyMask.v[2], AppConfig.MyMask.v[3]);
	TCPPutROMString(sktHTTP, (ROM BYTE*)HTTP_string);

}

void HTTPPrint_network_port_redirect(void)
{
	sprintf(HTTP_string, "%i", tcpipPortRedirect);
	TCPPutROMString(sktHTTP, HTTP_string);
}


/*********************************************************************
*
* 	Administration
*
**********************************************************************/
void HTTPPrint_login(void)
{
	int i;
	
	if(adminConfig.droitsLecture)
		TCPPutROMString(sktHTTP, (char*)adminConfig.login);
	else
	{
		sprintf(HTTP_string, adminConfig.login);
		for(i=0 ; i<strlen(HTTP_string) ; i++)
			HTTP_string[i] = '*';
		TCPPutROMString(sktHTTP, HTTP_string);			
	}
}

void HTTPPrint_login_password(void)
{
	int	i;
	
	if(adminConfig.droitsLecture)
		TCPPutROMString(sktHTTP, (char*)adminConfig.password);
	else
	{
		sprintf(HTTP_string, adminConfig.password);
		for(i=0 ; i<strlen(HTTP_string) ; i++)
			HTTP_string[i] = '*';
		TCPPutROMString(sktHTTP, HTTP_string);				
	}
}

/*********************************************************************
*
* 	client TCPIP
*
**********************************************************************/
/*********************************************************************
* 	Retourne la valeur du pointeur d'agenda
**********************************************************************/
void HTTPPrint_objets_ptr(void)
{
	sprintf(HTTP_string, "%i", tcpipClient_http_Ptr); 
	TCPPutROMString(sktHTTP, (ROM void*)HTTP_string);
}

void HTTPPrint_objets_Info(WORD type)
{
	int	i;
	

	HTTP_string[0] = 0;
//	if(tcpipClient[tcpipClient_http_Ptr-1].type != OBJET_RIEN)
//	{
		if(type == 0)
			sprintf(HTTP_string, tcpipClient[tcpipClient_http_Ptr-1].nom);
		if(type == 1)
			sprintf(HTTP_string, tcpipClient[tcpipClient_http_Ptr-1].serverName);
		if(type == 2)
			sprintf(HTTP_string, "%i", tcpipClient[tcpipClient_http_Ptr-1].port);	
		if(type == 3)
			sprintf(HTTP_string, tcpipClient[tcpipClient_http_Ptr-1].login);
		if(type == 4)
			sprintf(HTTP_string, tcpipClient[tcpipClient_http_Ptr-1].password);
		if(type == 5)
			sprintf(HTTP_string, "%d", tcpipClient[tcpipClient_http_Ptr-1].type);		
		
//	}
	if(!adminConfig.droitsLecture)
	{
		for(i=0 ; i<strlen(HTTP_string) ; i++)
			HTTP_string[i] = '*';
					
	}
	TCPPutROMString(sktHTTP, HTTP_string);		
}

/*********************************************************************
*
*
**********************************************************************/
void HTTPPrint_requete()
{
	if(http_Requete.utilise)
	{
	    curHTTP.callbackPos = TCPPutString(sktHTTP, (BYTE*)curHTTP.callbackPos);

       	TCPPutROMString(sktHTTP, (char*)http_Requete.reponse);
		http_Requete.utilise = FALSE;
	}
	else
	{
		TCPPutString(sktHTTP, (ROM BYTE*)"<reponse> </reponse>");	
	}		
}

/*********************************************************************
*
*	Retourne les infos du module
*
**********************************************************************/
void HTTPPrint_module_type()
{

	TCPPutString(sktHTTP, (ROM BYTE*)MODULE_TYPE);

}

/*********************************************************************
*
*	Reseaux Cired
*
**********************************************************************/
void HTTPPrint_cired_Ecriture(void)
{
	if(I2C_Etat == I2C_STATE_READ_WRITE || I2C_Etat == I2C_STATE_WRITE)
		TCPPutROMString(sktHTTP, "1");
	else
		TCPPutROMString(sktHTTP, "0");

}

void HTTPPrint_cired_Lecture(void)
{
	if(I2C_Etat == I2C_STATE_READ_WRITE || I2C_Etat == I2C_STATE_READ)
		TCPPutROMString(sktHTTP, "1");
	else
		TCPPutROMString(sktHTTP, "0");

}

void HTTPPrint_cired_Zone(void)
{
	int i;
	
	i = (I2C_AdrH - 0xF0) / 2 + 1;
	sprintf(HTTP_string, "%i", i);
	TCPPutROMString(sktHTTP, HTTP_string);
}
void HTTPPrint_cired_adrl(void)
{
	int i;
	
	i = I2C_ADRL;
	sprintf(HTTP_string, "%i", i);
	TCPPutROMString(sktHTTP, HTTP_string);
}


/*********************************************************************
*
*	Nom de l'objet connectée
*
**********************************************************************/
void HTTPPrint_objet_nom(void)
{

	if(strlen(objetNom) > 0)
		TCPPutROMString(sktHTTP, objetNom);
	else
		TCPPutROMString(sktHTTP, " ");
}


#endif
