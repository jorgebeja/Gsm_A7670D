/*****************************************************************************
*
* 	Nom du projet:       	Cired GSM 24EP
* 	Nom du fichier:			main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		20 décembre 2013
* 	Derniere modification:	
*
*****************************************************************************/

/*****************************************************************************
* 
*		Type		: reset de l'eeprom est configuration des paramatres par defaut
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void reset_EEPROM();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des configs (IP) sur l'eeprom
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_IP();
void config_Read_IP();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des configs (Login et Passwrod) sur l'eeprom
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_LoginPass();
void config_Read_LoginPass();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture info client tcpip
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_tcpipClient();
void config_Write_tcpipClient(int ptr);

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des clés de cryptage
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_cKey(int keyNum);
void config_Write_cMode();
void config_Read_cKey();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture reseaux cired
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_reseauxCired();
void config_Write_reseauxCired();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture des droits d'ecriture/lecture
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_Droits();
void config_Read_Droits();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture de l'adresse haute i2c
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_I2CAdrH();
void config_Read_I2CAdrH();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture code pin
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Read_pin();
void config_Write_pin();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture nom de l'objet connectée
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void config_Write_ObjetNom();
void config_Read_ObjetNom();

/*****************************************************************************
* 
*		Type		: sauvegarde/lecture etat d'alertes
*
*		commentaire	: 
*		
*   	Entrée		: 
*                             
*****************************************************************************/
void alerte_Read_Etat();
void alerte_Write_Etat(BOOL sms, int alerte);

