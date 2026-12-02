/*****************************************************************************
*
* 	Nom du projet:       	Cired GSM 24EP
* 	Nom du fichier:			EEPROM_Custom.c
*	Fichier dépendant:		EEPROM_Custom.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		2 décembre 2014
* 	Derniere modification:	
*
*****************************************************************************/

#include	"Main.h"
#include	<ctype.h>

double		EEPROM_i;

/*****************************************************************************
* 
*		Type		: reset de l'eeprom est configuration des paramatres par defaut
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void reset_EEPROM()
{
	int i, j;

  	EEPROM_i = EEPROM_FIN;
 
	// efface l'eeprom
	for(EEPROM_i=0 ; EEPROM_i<EEPROM_FIN ; EEPROM_i++)
	{
		EEPROMWriteByte(0x00, EEPROM_i);
		ClrWdt();
	}
	
	// nom 
	sprintf(objetNom, "CIRED GSM-passerelle");
	config_Write_ObjetNom();
	ClrWdt();
	
	AppConfig.MyIPAddr.v[0] = MY_DEFAULT_IP_ADDR_BYTE1;
	AppConfig.MyIPAddr.v[1] = MY_DEFAULT_IP_ADDR_BYTE2;
	AppConfig.MyIPAddr.v[2] = MY_DEFAULT_IP_ADDR_BYTE3;
	AppConfig.MyIPAddr.v[3] = MY_DEFAULT_IP_ADDR_BYTE4;	
	
	AppConfig.MyMask.v[0] = MY_DEFAULT_MASK_BYTE1;
	AppConfig.MyMask.v[1] = MY_DEFAULT_MASK_BYTE2;
	AppConfig.MyMask.v[2] = MY_DEFAULT_MASK_BYTE3;
	AppConfig.MyMask.v[3] = MY_DEFAULT_MASK_BYTE4;

	AppConfig.MyGateway.v[0] = MY_DEFAULT_GATE_BYTE1;
	AppConfig.MyGateway.v[1] = MY_DEFAULT_GATE_BYTE2;
	AppConfig.MyGateway.v[2] = MY_DEFAULT_GATE_BYTE3;
	AppConfig.MyGateway.v[3] = MY_DEFAULT_GATE_BYTE4;
	
	AppConfig.PrimaryDNSServer.v[0] = MY_DEFAULT_PRIMARY_DNS_BYTE1;
	AppConfig.PrimaryDNSServer.v[1] = MY_DEFAULT_PRIMARY_DNS_BYTE2;
	AppConfig.PrimaryDNSServer.v[2] = MY_DEFAULT_PRIMARY_DNS_BYTE3;
	AppConfig.PrimaryDNSServer.v[3] = MY_DEFAULT_PRIMARY_DNS_BYTE4;

	AppConfig.SecondaryDNSServer.v[0] = MY_DEFAULT_SECONDARY_DNS_BYTE1;
	AppConfig.SecondaryDNSServer.v[1] = MY_DEFAULT_SECONDARY_DNS_BYTE2;
	AppConfig.SecondaryDNSServer.v[2] = MY_DEFAULT_SECONDARY_DNS_BYTE3;
	AppConfig.SecondaryDNSServer.v[3] = MY_DEFAULT_SECONDARY_DNS_BYTE4;
	
	// port de redirection
	tcpipPortRedirect = 0;
	
	config_Write_IP();
	ClrWdt();
	
	sprintf(adminConfig.login, TELNET_USERNAME);
	sprintf(adminConfig.password, TELNET_PASSWORD);
	config_Write_LoginPass();
	ClrWdt();
	
	ciredCtx.mode = 0;
	config_Write_cMode();
	ClrWdt();
	
	// droits d'admin ecriture actif 5 min
	adminConfig.droitsEcriture = ADMIN_DROITS_TIMEOUT;
	adminConfig.droitsEcritureTimeout = 300;
	adminConfig.droitsLecture = TRUE;
	config_Write_Droits();
	ClrWdt();
	
	// reset cired activé en lecture et ecriture
	I2C_Etat = I2C_STATE_READ_WRITE;
	config_Write_reseauxCired();
	ClrWdt();
	
	I2C_AdrH = I2C_ADRH;
	config_Write_I2CAdrH();
	ClrWdt();
	
	// reset info tcpip client
	for(i=0 ; i<TCPIP_CLIENT_NUM ; i++)
	{
		for(j=0 ; j<EEPROM_OBJETS_CONNECTE_NOM_TAILLE ; j++)
			tcpipClient[i].nom[j] = 0x00;
		// ip
		for(j=0 ; j<EEPROM_OBJETS_CONNECTE_IP_TAILLE ; j++)
			tcpipClient[i].serverName[j] = 0x00;
			
	
		// login
		for(j=0 ; j<EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE ; j++)
			tcpipClient[i].login[j] = 0x00;
			
		// password
		for(j=0 ; j<EEPROM_OBJETS_CONNECTE_PW_TAILLE ; j++)
			tcpipClient[i].password[j] = 0x00;
			
		// port		
		tcpipClient[i].port = 0x00;		
		// type
		tcpipClient[i].type = 0x00;	
		
		config_Write_tcpipClient(i);
		ClrWdt();			
	}		
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des configs (IP) sur l'eeprom
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_IP()
{
	int	j;
	
	// sauvegarde ip, mask, gw
	for(j=0 ; j<4 ; j++)
	{
		ClrWdt();
		
		EEPROMWriteByte(AppConfig.MyIPAddr.v[j],EEPROM_CONFIG_IP_DEBUT+j);
		EEPROMWriteByte(AppConfig.MyMask.v[j],EEPROM_CONFIG_IP_DEBUT+j+4);
		EEPROMWriteByte(AppConfig.MyGateway.v[j],EEPROM_CONFIG_IP_DEBUT+j+8);
		EEPROMWriteByte(AppConfig.PrimaryDNSServer.v[j],EEPROM_CONFIG_IP_DEBUT+j+12);
		EEPROMWriteByte(AppConfig.SecondaryDNSServer.v[j],EEPROM_CONFIG_IP_DEBUT+j+16);	
	}
	EEPROM_i = tcpipPortRedirect&0x00FF;
	EEPROMWriteByte(EEPROM_i, EEPROM_CONFIG_PORT_DEBUT);
	EEPROM_i = (tcpipPortRedirect&0xFF00)>>8;
	EEPROMWriteByte(EEPROM_i, EEPROM_CONFIG_PORT_DEBUT+1);			
}
void config_Read_IP()
{
	int	j;
	
	// sauvegarde ip, mask, gw
	for(j=0 ; j<4 ; j++)
	{
		ClrWdt();
		
		AppConfig.MyIPAddr.v[j] = EEPROMReadByte(EEPROM_CONFIG_IP_DEBUT+j);
		AppConfig.MyMask.v[j] = EEPROMReadByte(EEPROM_CONFIG_IP_DEBUT+j+4);
		AppConfig.MyGateway.v[j] = EEPROMReadByte(EEPROM_CONFIG_IP_DEBUT+j+8);
		AppConfig.PrimaryDNSServer.v[j] = EEPROMReadByte(EEPROM_CONFIG_IP_DEBUT+j+12);		
		AppConfig.SecondaryDNSServer.v[j] = EEPROMReadByte(EEPROM_CONFIG_IP_DEBUT+j+16);
					
	}
	EEPROM_i = EEPROMReadByte( EEPROM_CONFIG_PORT_DEBUT);
	tcpipPortRedirect = EEPROMReadByte( EEPROM_CONFIG_PORT_DEBUT+1)*0x100 + EEPROM_i;
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des configs (Login et Passwrod) sur l'eeprom
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_LoginPass()
{
	int	i;
	
	// sauvegarde ip, mask, gw
	for(i=0 ; i<16 ; i++)
	{
		ClrWdt();
		
		EEPROMWriteByte(adminConfig.login[i], EEPROM_CONFIG_LOGIN_DEBUT+i);
		EEPROMWriteByte(adminConfig.password[i], EEPROM_CONFIG_PASSWORD_DEBUT+i);			
	}
}
void config_Read_LoginPass()
{
	int	i;
	
	// sauvegarde ip, mask, gw
	for(i=0 ; i<16 ; i++)
	{
		ClrWdt();
		
		adminConfig.login[i] = EEPROMReadByte(EEPROM_CONFIG_LOGIN_DEBUT+i);
		Nop();
		if(adminConfig.login[i] == -1) adminConfig.login[i] = 0x00;
			adminConfig.password[i] = EEPROMReadByte(EEPROM_CONFIG_PASSWORD_DEBUT+i);
		if(adminConfig.password[i] == -1) adminConfig.password[i] = 0x00;			
	}
	
}
	
/*****************************************************************************
* 
*		Type		: sauvegarde/lecture info client tcpip
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_tcpipClient(int ptr)
{
	DWORD 	j;
	int		i; 
	
	ClrWdt();
	
	j = EEPROM_OBJETS_CONNECTE_NOM_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_NOM_TAILLE);
	// 
	for(i=0 ; i<EEPROM_OBJETS_CONNECTE_NOM_TAILLE ; i++)
		EEPROMWriteByte(tcpipClient[ptr].nom[i], j+i);
		
	// ip
	j = EEPROM_OBJETS_CONNECTE_IP_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_IP_TAILLE);
	// 
	for(i=0 ; i<EEPROM_OBJETS_CONNECTE_IP_TAILLE ; i++)
		EEPROMWriteByte(tcpipClient[ptr].serverName[i], j+i);

	// login
	j = EEPROM_OBJETS_CONNECTE_LOGIN_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE);
	// 
	for(i=0 ; i<EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE ; i++)
		EEPROMWriteByte(tcpipClient[ptr].login[i], j+i);
		
	// password
	j = EEPROM_OBJETS_CONNECTE_PW_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_PW_TAILLE);
	// 
	for(i=0 ; i<EEPROM_OBJETS_CONNECTE_PW_TAILLE ; i++)
		EEPROMWriteByte(tcpipClient[ptr].password[i], j+i);
		
	// port		
	j = EEPROM_OBJETS_CONNECTE_PORT_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_PORT_TAILLE);	
		
	i = (tcpipClient[ptr].port&0xFF00) >> 8;			
	EEPROMWriteByte(i, j);
	i = (tcpipClient[ptr].port&0x00FF);			
	EEPROMWriteByte(i, j+1);	
	
	// type
	j = EEPROM_OBJETS_CONNECTE_TYPE_DEBUT+(ptr*EEPROM_OBJETS_CONNECTE_TYPE_TAILLE);;	
	EEPROMWriteByte(tcpipClient[ptr].type, j);			
}
void config_Read_tcpipClient()
{
	DWORD	i, j, k, l;

	for(k=0 ; k<TCPIP_CLIENT_NUM ; k++)
	{
		ClrWdt();
		
		j = EEPROM_OBJETS_CONNECTE_NOM_DEBUT+(k*EEPROM_OBJETS_CONNECTE_NOM_TAILLE);	
		// nom
		for(i=0 ; i<EEPROM_OBJETS_CONNECTE_NOM_TAILLE ; i++)
		{
			tcpipClient[k].nom[i] = EEPROMReadByte(j+i);
			if(tcpipClient[k].nom[i] == -1) tcpipClient[k].nom[i] = 0x00;		
		}
			
		j = EEPROM_OBJETS_CONNECTE_IP_DEBUT+(k*EEPROM_OBJETS_CONNECTE_IP_TAILLE);	
		// ip
		for(i=0 ; i<EEPROM_OBJETS_CONNECTE_IP_TAILLE ; i++)
		{
			tcpipClient[k].serverName[i] = EEPROMReadByte(j+i);
			if(tcpipClient[k].serverName[i] == -1) tcpipClient[k].serverName[i] = 0x00;		
		}
		
		j = EEPROM_OBJETS_CONNECTE_LOGIN_DEBUT+(k*EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE);	
		// login
		for(i=0 ; i<EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE ; i++)
		{
			tcpipClient[k].login[i] = EEPROMReadByte(j+i);
			if(tcpipClient[k].login[i] == -1) tcpipClient[k].login[i] = 0x00;		
		}
		
		j = EEPROM_OBJETS_CONNECTE_PW_DEBUT+(k*EEPROM_OBJETS_CONNECTE_PW_TAILLE);
		// password
		for(i=0 ; i<EEPROM_OBJETS_CONNECTE_PW_TAILLE ; i++)
		{
			tcpipClient[k].password[i] = EEPROMReadByte(j+i);
			if(tcpipClient[k].password[i] == -1) tcpipClient[k].password[i] = 0x00;		
		}
		
		l = EEPROM_OBJETS_CONNECTE_PORT_DEBUT+(k*EEPROM_OBJETS_CONNECTE_PORT_TAILLE);
				
		// port de redirection
		i = EEPROMReadByte(l);
		i = i << 8;
		j = EEPROMReadByte(l+1);
		tcpipClient[k].port = i+j;	
		
		// type
		tcpipClient[k].type = EEPROMReadByte(EEPROM_OBJETS_CONNECTE_TYPE_DEBUT+(k*EEPROM_OBJETS_CONNECTE_TYPE_TAILLE));	
	}
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des clés de cryptage
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_cKey()
{
	DWORD	i, j;
	
	// lecture du mode cryptage
	ciredCtx.mode = EEPROMReadByte(EEPROM_CONFIG_CMODE_DEBUT);
	
	// lecture des clés
	for(j=0 ; j<CIRED_CRYPTE_KEY_NUM ; j++)
	{
		for(i=0 ; i<CIRED_CRYPTE_KEY_SIZE ; i++)
			ciredCtx.key[j][i] = EEPROMReadByte(EEPROM_CONFIG_CKEY_DEBUT+i+(j*CIRED_CRYPTE_KEY_SIZE));
		/* 02/12/2026 : tester le 1er caractere, pas l'adresse du tableau */
		if(!isalnum((unsigned char)ciredCtx.key[j][0]))
		{
			for(i=0 ; i<CIRED_CRYPTE_KEY_SIZE ; i++)
				ciredCtx.key[j][i] = 0x00;			
		}
	}
	
}

void config_Write_cMode()
{
	EEPROMWriteByte(ciredCtx.mode, EEPROM_CONFIG_CMODE_DEBUT);

}

void config_Write_cKey(int keyNum)
{
	DWORD	i;	
	
	for(i=0 ; i<CIRED_CRYPTE_KEY_SIZE ; i++)
	{
		EEPROMWriteByte(ciredCtx.key[keyNum][i], EEPROM_CONFIG_CKEY_DEBUT+i+(keyNum*CIRED_CRYPTE_KEY_SIZE));
	}	

}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture reseaux cired
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_reseauxCired()
{
	// lecture du mode cryptage
	I2C_Etat = EEPROMReadByte(EEPROM_CONFIG_RESEAUX_DEBUT);
}

void config_Write_reseauxCired()
{
	EEPROMWriteByte(I2C_Etat, EEPROM_CONFIG_RESEAUX_DEBUT);

}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture code pin
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_pin()
{
	DWORD	i;
	
	for(i=0 ; i<4 ; i++)
	{
		Gsm_CodePin[i] = EEPROMReadByte(EEPROM_CODE_PIN_DEBUT+i);
	}
}
void config_Write_pin()
{
	DWORD	i;
	
	for(i=0 ; i<4 ; i++)
	{
		EEPROMWriteByte(Gsm_CodePin[i], EEPROM_CODE_PIN_DEBUT+i);
	}
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des droits d'ecriture/lecture
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_Droits()
{
	// sauvegarde droits
	EEPROMWriteByte(adminConfig.droitsEcriture, EEPROM_ADMIN_DROITS_ECRITURE_DEBUT);
	EEPROMWriteByte(adminConfig.droitsLecture, EEPROM_ADMIN_DROITS_LECTURE_DEBUT);			

}
void config_Read_Droits()
{
	
	adminConfig.droitsEcriture = adminConfig.droitsLecture = 0;
	// lecture
 	adminConfig.droitsEcriture = EEPROMReadByte(EEPROM_ADMIN_DROITS_ECRITURE_DEBUT);
 	if(adminConfig.droitsEcriture == ADMIN_DROITS_TIMEOUT)
 		adminConfig.droitsEcritureTimeout = 300;
	adminConfig.droitsLecture = EEPROMReadByte(EEPROM_ADMIN_DROITS_LECTURE_DEBUT);
	
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture de l'adresse haute i2c
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_I2CAdrH()
{
	// sauvegarde droits
	EEPROMWriteByte(I2C_AdrH, EEPROM_I2C_ADRH);			

}
void config_Read_I2CAdrH()
{
	// lecture
 	I2C_AdrH = EEPROMReadByte(EEPROM_I2C_ADRH);
 	if(I2C_AdrH != 0xF0 && I2C_AdrH != 0xF2 && I2C_AdrH != 0xF4 && I2C_AdrH != 0xF6)
 	{
		EEPROMWriteByte(I2C_ADRH, EEPROM_I2C_ADRH);	
		I2C_AdrH = I2C_ADRH;
	}
	
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture nom de l'objet connectée
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_ObjetNom()
{
	int	i;

	for(i=0 ; i<EEPROM_OBJET_NOM_TAILLE ; i++)
	{
		EEPROMWriteByte(objetNom[i], EEPROM_OBJET_NOM_DEBUT+i);
	}	
}
void config_Read_ObjetNom()
{
	int	i;

	for(i=0 ; i<EEPROM_OBJET_NOM_TAILLE ; i++)
	{
		objetNom[i] = EEPROMReadByte(EEPROM_OBJET_NOM_DEBUT+i);
	}	
}

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture etat d'alertes
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void alerte_Read_Etat()
{
	DWORD	i, j;
	
	for(i=0 ; i<ALERTE_NUM ; i++)
	{
		j = EEPROMReadByte(EEPROM_ALERTE_SMS_SAVE_DEBUT+i);
		if(j == 1)
			AlerteFlag[i].trigger = TRUE;
		else
			AlerteFlag[i].trigger = FALSE;	
		
		j = EEPROMReadByte(EEPROM_ALERTE_MAIL_SAVE_DEBUT+i);
		if(j == 1)
			AlerteMail[i].trigger = TRUE;
		else
			AlerteMail[i].trigger = FALSE;			
	}
}
void alerte_Write_Etat(BOOL sms, int alerte)
{
    DWORD adresse;
    BYTE valeur;

    if(alerte < 0 || alerte >= ALERTE_NUM)
        return;

    if(sms)
    {
        adresse = EEPROM_ALERTE_SMS_SAVE_DEBUT + alerte;
        valeur = (BYTE)(AlerteFlag[alerte].trigger ? 1 : 0);
        /* Sauvegarder seulement si le changement est reel :
         * 25LC1024 : endurance physique specifiee par page. */
        if(EEPROMReadByte(adresse) != valeur)
            EEPROMWriteByte(valeur, adresse);
        AlerteFlag[alerte].save = FALSE;
    }
    else
    {
        adresse = EEPROM_ALERTE_MAIL_SAVE_DEBUT + alerte;
        valeur = (BYTE)(AlerteMail[alerte].trigger ? 1 : 0);
        /* Sauvegarder seulement si le changement est reel :
         * 25LC1024 : endurance physique specifiee par page. */
        if(EEPROMReadByte(adresse) != valeur)
            EEPROMWriteByte(valeur, adresse);
        AlerteMail[alerte].save = FALSE;
    }
}
