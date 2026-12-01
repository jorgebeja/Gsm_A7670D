#ifndef MAIN_H

/*****************************************************************************
*
* 	Nom du projet:       	Cired IR
* 	Nom du fichier:			main.h
* 	Processor:       		PIC24
* 	Compiler:       		MPLAB C30 V3.10
* 	Linker:          		MPLAB LINK30
* 	Date de creation:		20 décembre 2013
* 	Derniere modification:	
*
*****************************************************************************/



/*******************************************************************
*	LIBRARIE MICROCHIP
********************************************************************/
#include 	<p24EP256GP206.h>

#include 	<string.h>
#include 	<stdio.h>
#include 	<stdlib.h>
#include 	<math.h>

#include 	"GenericTypeDefs.h"
#include 	"HardwareProfile.h"

// cryptage
#include 	"Cryptage/cryptage.h"

// Include all headers for any enabled TCPIP Stack functions
#include 	"TCPIP Stack\TCPIP.h"

// commande TCPIP
#include 	"TCPIPConfig.h"

/*******************************************************************
*	LIBRARIE PERSO
********************************************************************/

#include 	"Uart\USART.h"

#include	"Alim\Alim.h"

#include	"I2C\I2CDefs.h"
#include	"I2C\I2C_Master.h"
#include	"I2C\I2C_Slave.h"
#include	"I2C\I2C_SlaveCmd.h"

#include 	"Alerte\Alerte.h"
#include 	"EEPROM\EEPROM.h"
#include 	"EEPROM\EEPROM_Custom.h"

#include 	"Agenda\Agenda.h"

#include 	"Gsm\Gsm.h"
#include 	"Gsm\GsmRtcc.h"
#include 	"Gsm\GsmSMS.h"
#include 	"Gsm\GsmInfo.h"

#include 	"TCPIP Cmd\TCPIP_Cmd.h"
#include 	"TCPIP Client\TCPIP_Client.h"

#include "A7670G_Config.h"

#define		OUTPUT							0
#define		INPUT							1

#define		CARRIAGE_RETURN					0x0D
#define		LINE_FEED						0x0A

#define         MODULE_TYPE                                             "CIRED_GSM_GATEWAY"

/*****************************************************************************
*	Table de code de retours
*****************************************************************************/

// I2C
#define	 CODE_I2C_ACK_ADRL					101		// erreur ack adresse basse 
#define	 CODE_I2C_ACK_ADRH					102		// erreur ack adresse haute

#define	 CODE_I2C_STATE_OFF					110		// etat I2C off
#define	 CODE_I2C_STATE_READ				111		// etat I2C lecture
#define	 CODE_I2C_STATE_WRITE				112		// etat I2C ecriture
#define	 CODE_I2C_STATE_ON					113		// etat I2C on (lecture et ecriture)

// requete
#define	 CODE_REQ_ADRH_ERREUR				201		// erreur dans l'adresse haute 
#define	 CODE_REQ_ADRL_ERREUR				202		// erreur dans l'adresse basse 
#define	 CODE_REQ_RELAIS_ERREUR				203		// erreur dans l'argument relais 
#define	 CODE_REQ_ETAT_ERREUR				204		// erreur dans l'argument etat
#define	 CODE_REQ_CMD_ERREUR				205		// erreur dans l'argument cmd
#define	 CODE_REQ_FLAG_ERREUR				206		// erreur dans l'argument flag
#define	 CODE_REQ_TEMPS_ERREUR				207		// erreur dans l'argument temps
#define	 CODE_REQ_VALEUR_ERREUR				208		// erreur dans l'argument valeur
#define	 CODE_REQ_CANAL_ERREUR				209		// erreur dans l'argument canal
#define	 CODE_REQ_GROUPE_ERREUR				210		// erreur dans l'argument groupe
#define	 CODE_REQ_OFFSET_ERREUR				211		// erreur dans l'argument offset
#define	 CODE_REQ_RGB_ERREUR				212		// erreur dans l'argument rouge, vert ou bleu
#define	 CODE_REQ_SAVE_ERREUR				213		// erreur dans l'argument save
#define	 CODE_REQ_COULEUR_ERREUR			214		// erreur dans l'argument des couleur
#define	 CODE_REQ_TRAME_NUM					215		// erreur dans l'argument de numéro de trame
#define	 CODE_REQ_PW                        216		// erreur dans l'argument password

#define	 CODE_REQ_GSM_ALERTE_PARAM_ERREUR	224		// erreur dans l'argument du parametres des alertes
#define	 CODE_REQ_GSM_ALERTE_NUM_ERREUR		225		// erreur numéro d'alertes
#define	 CODE_REQ_GSM_AGENDA_PARAM_ERREUR	226		// erreur dans l'argument du parametres des agenda
#define	 CODE_REQ_GSM_AGENDA_NUM_ERREUR		227		// erreur numéro d'agenda

#define	 CODE_REQ_CYCLE_NBR_ERREUR			234		// erreur dans l'argument 
#define	 CODE_REQ_CYCLE_TEMP_ERREUR			235		// erreur dans l'argument 
#define	 CODE_REQ_IMP_NBR_ERREUR			236		// erreur dans l'argument 
#define	 CODE_REQ_IMP_TEMP_ERREUR			237		// erreur dans l'argument 

#define	 CODE_REQ_SCE_PTR_ERREUR			248		// erreur dans le pointeur scenario

#define	 CODE_REQ_INVALIDE					300		// requete invalide

// objet connecté
#define	 CODE_REQ_OC_NUM				501		// erreur dans le numéro d'objet connecté

// securite
#define	 CODE_SECURITE_KEY_ERREUR			901		// la clé de sécurité n'est pas valide

/*****************************************************************************
*	Date de programmation du module
*****************************************************************************/
#define		PROG_JOUR						20	
#define		PROG_MOIS						12
#define  	PROG_ANNEE						13

/*********************************************************************
*	Version
*
*	XX Y ZZ
*	XX 	Type de carte
*	Y	Version de la carte
*	ZZ	Version du programme
*
********************************************************************/
#define			VERSION_TYPE_1				'1'
#define			VERSION_TYPE_2				'0'
#define			VERSION_CARTE				'3'
#define			VERSION_SOFT_1				'1'
#define			VERSION_SOFT_2				'0'

/*****************************************************************************
*	adressage EEPROM
*
*
*	Alertes :
*	(80 + 10) * 264 = 23670 octets
*	Agenda :
*	(24 + 1 + 1) * 100 = 2600 octets
*	Config :
*	12 + 16 + 16 + 1 + 1 = 46 octets
*	clé de cryptage
*	128 * 4 = 512 octets
*
*	total = 
*
*****************************************************************************/

#define	EEPROM_CONFIG_IP_DEBUT				0L
#define	EEPROM_CONFIG_IP_TAILLE				4*5L
#define	EEPROM_CONFIG_IP_FIN				EEPROM_CONFIG_IP_DEBUT+EEPROM_CONFIG_IP_TAILLE

#define	EEPROM_CONFIG_LOGIN_DEBUT			EEPROM_CONFIG_IP_FIN
#define	EEPROM_CONFIG_LOGIN_TAILLE			16L
#define	EEPROM_CONFIG_LOGIN_FIN				EEPROM_CONFIG_LOGIN_DEBUT+EEPROM_CONFIG_LOGIN_TAILLE	

#define	EEPROM_CONFIG_PASSWORD_DEBUT		EEPROM_CONFIG_LOGIN_FIN
#define	EEPROM_CONFIG_PASSWORD_TAILLE		16L
#define	EEPROM_CONFIG_PASSWORD_FIN			EEPROM_CONFIG_PASSWORD_DEBUT+EEPROM_CONFIG_PASSWORD_TAILLE

#define	EEPROM_CONFIG_RESEAUX_DEBUT			EEPROM_CONFIG_PASSWORD_FIN
#define	EEPROM_CONFIG_RESEAUX_TAILLE		1L
#define	EEPROM_CONFIG_RESEAUX_FIN			EEPROM_CONFIG_RESEAUX_DEBUT+EEPROM_CONFIG_RESEAUX_TAILLE

#define	EEPROM_CONFIG_CMODE_DEBUT			EEPROM_CONFIG_RESEAUX_FIN
#define	EEPROM_CONFIG_CMODE_TAILLE			1L
#define	EEPROM_CONFIG_CMODE_FIN				EEPROM_CONFIG_CMODE_DEBUT+EEPROM_CONFIG_CMODE_TAILLE

#define	EEPROM_CONFIG_CKEY_DEBUT			EEPROM_CONFIG_CMODE_FIN
#define	EEPROM_CONFIG_CKEY_TAILLE			4*128L
#define	EEPROM_CONFIG_CKEY_FIN				EEPROM_CONFIG_CKEY_DEBUT+EEPROM_CONFIG_CKEY_TAILLE

#define	EEPROM_ADMIN_DROITS_ECRITURE_DEBUT	EEPROM_CONFIG_CKEY_FIN
#define	EEPROM_ADMIN_DROITS_LECTURE_DEBUT	EEPROM_CONFIG_CKEY_FIN+1
#define	EEPROM_ADMIN_DROITS_TAILLE			2L
#define	EEPROM_ADMIN_DROITS_FIN				EEPROM_ADMIN_DROITS_ECRITURE_DEBUT+EEPROM_ADMIN_DROITS_TAILLE
	
// zone (adresse I2C haute)
#define	EEPROM_I2C_ADRH						EEPROM_ADMIN_DROITS_FIN
#define	EEPROM_I2C_ADRH_TAILLE				1L
#define	EEPROM_I2C_ADRH_FIN					EEPROM_I2C_ADRH+EEPROM_I2C_ADRH_TAILLE

// nom de la carte
#define	EEPROM_OBJET_NOM_DEBUT				EEPROM_I2C_ADRH_FIN
#define	EEPROM_OBJET_NOM_TAILLE				32L
#define	EEPROM_OBJET_NOM_FIN				EEPROM_OBJET_NOM_DEBUT+EEPROM_OBJET_NOM_TAILLE

// port de direction
#define	EEPROM_CONFIG_PORT_DEBUT			EEPROM_OBJET_NOM_FIN
#define	EEPROM_CONFIG_PORT_TAILLE			2L
#define	EEPROM_CONFIG_PORT_FIN				EEPROM_CONFIG_PORT_DEBUT+EEPROM_CONFIG_PORT_TAILLE

#define	EEPROM_ALERTE_DEBUT					EEPROM_CONFIG_PORT_FIN
#define	EEPROM_ALERTE_TAILLE				266*170L
#define	EEPROM_ALERTE_FIN					EEPROM_ALERTE_DEBUT+EEPROM_ALERTE_TAILLE

#define	EEPROM_AGENDA_DEBUT					EEPROM_ALERTE_FIN
#define	EEPROM_AGENDA_TAILLE				100*25L
#define	EEPROM_AGENDA_FIN					EEPROM_AGENDA_DEBUT+EEPROM_AGENDA_TAILLE

#define	EEPROM_AGENDA_ACTIF_DEBUT			EEPROM_AGENDA_FIN
#define	EEPROM_AGENDA_ACTIF_TAILLE			100L
#define	EEPROM_AGENDA_ACTIF_FIN				EEPROM_AGENDA_ACTIF_DEBUT+EEPROM_AGENDA_ACTIF_TAILLE

#define	EEPROM_OBJETS_CONNECTE_NOM_DEBUT	EEPROM_AGENDA_ACTIF_FIN
#define	EEPROM_OBJETS_CONNECTE_NOM_TAILLE	32L
#define	EEPROM_OBJETS_CONNECTE_NOM_FIN		EEPROM_OBJETS_CONNECTE_NOM_DEBUT+(EEPROM_OBJETS_CONNECTE_NOM_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_OBJETS_CONNECTE_IP_DEBUT		EEPROM_OBJETS_CONNECTE_NOM_FIN
#define	EEPROM_OBJETS_CONNECTE_IP_TAILLE	32L
#define	EEPROM_OBJETS_CONNECTE_IP_FIN		EEPROM_OBJETS_CONNECTE_IP_DEBUT+(EEPROM_OBJETS_CONNECTE_IP_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_OBJETS_CONNECTE_LOGIN_DEBUT	EEPROM_OBJETS_CONNECTE_IP_FIN
#define	EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE	16L
#define	EEPROM_OBJETS_CONNECTE_LOGIN_FIN	EEPROM_OBJETS_CONNECTE_LOGIN_DEBUT+(EEPROM_OBJETS_CONNECTE_LOGIN_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_OBJETS_CONNECTE_PW_DEBUT		EEPROM_OBJETS_CONNECTE_LOGIN_FIN
#define	EEPROM_OBJETS_CONNECTE_PW_TAILLE	16L
#define	EEPROM_OBJETS_CONNECTE_PW_FIN		EEPROM_OBJETS_CONNECTE_PW_DEBUT+(EEPROM_OBJETS_CONNECTE_PW_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_OBJETS_CONNECTE_PORT_DEBUT	EEPROM_OBJETS_CONNECTE_PW_FIN
#define	EEPROM_OBJETS_CONNECTE_PORT_TAILLE	2L
#define	EEPROM_OBJETS_CONNECTE_PORT_FIN		EEPROM_OBJETS_CONNECTE_PORT_DEBUT+(EEPROM_OBJETS_CONNECTE_PORT_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_OBJETS_CONNECTE_TYPE_DEBUT	EEPROM_OBJETS_CONNECTE_PORT_FIN
#define	EEPROM_OBJETS_CONNECTE_TYPE_TAILLE	1L
#define	EEPROM_OBJETS_CONNECTE_TYPE_FIN		EEPROM_OBJETS_CONNECTE_TYPE_DEBUT+(EEPROM_OBJETS_CONNECTE_TYPE_TAILLE*TCPIP_CLIENT_NUM)

#define	EEPROM_CODE_PIN_DEBUT				EEPROM_OBJETS_CONNECTE_TYPE_FIN
#define	EEPROM_CODE_PIN_TAILLE				4L
#define	EEPROM_CODE_PIN_FIN					EEPROM_CODE_PIN_DEBUT+(EEPROM_CODE_PIN_TAILLE)

#define	EEPROM_ALERTE_SMS_SAVE_DEBUT		EEPROM_CODE_PIN_FIN
#define	EEPROM_ALERTE_SMS_SAVE_TAILLE		ALERTE_NUM
#define	EEPROM_ALERTE_SMS_SAVE_FIN			EEPROM_ALERTE_SMS_SAVE_DEBUT+EEPROM_ALERTE_SMS_SAVE_TAILLE

#define	EEPROM_ALERTE_MAIL_SAVE_DEBUT		EEPROM_ALERTE_SMS_SAVE_FIN
#define	EEPROM_ALERTE_MAIL_SAVE_TAILLE		ALERTE_NUM
#define	EEPROM_ALERTE_MAIL_SAVE_FIN			EEPROM_ALERTE_MAIL_SAVE_DEBUT+EEPROM_ALERTE_MAIL_SAVE_TAILLE

#define	EEPROM_FIN							EEPROM_ALERTE_MAIL_SAVE_FIN

/*****************************************************************************
*    Variables	                             
*****************************************************************************/


// reseaux cired activé/désactivé
#define	ADMIN_DROITS_OFF		0
#define	ADMIN_DROITS_ON			1
#define	ADMIN_DROITS_TIMEOUT	2

typedef struct
{		
	// droits d'aministration activé/désactivé
	int		droitsEcriture;
	int		droitsEcritureTimeout;
	// droits de lecture info activé/desactivé
	BOOL	droitsLecture;
	
	// login et mot de passe d'acces au site
	char	login[17];
	char	password[17];
		
}ADMIN;
extern 	ADMIN		adminConfig;

// nom de l'objet connecté
extern	char		objetNom[EEPROM_OBJET_NOM_TAILLE];

// clé de validation ok/erreur
extern	BOOL   		httpCiredKey;

// etat d'init de la carte
extern 	BOOL		mainInit;

// demande de reset de l'eeprom
extern	int			mainResetEEPROMTimeout;

// compteur de reset
extern	int		    mainInitTimer;
// reboot du module
extern	BOOL		mainReboot;
extern	int			mainRebootTimer;

// reseaux tcpip déconnecté
extern	BOOL		tcpipDeconnect;
extern	int			tcpipPortRedirect;

// debug debut
extern volatile unsigned int GSM_Debug_Cause_Reset;
// debug fin

/*****************************************************************************
*    
*		Fonction principale du programmes
*	                             
*****************************************************************************/
int main();

/*****************************************************************************
* 
*		Type		: Mapping des PINs du µc
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void Mapping_Init();

/*****************************************************************************
* 
*		Type		: Init du µc
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void Pic_Init();

/*****************************************************************************
* 
*		Type		: Init general du programme
*
*		commentaire	: 
*		
*   	Entrée		: AUCUN
*		Sortie		: AUCUN
*                             
*****************************************************************************/
void General_Init();

/*****************************************************************************
* 
*		Type		: controle des interruptions
*
*		commentaire	: 
*		
*   	Entrée		: bool active -> activer/désactiver les intérruptions
*                             
*****************************************************************************/
void InterruptionControl(BOOL active);

/*****************************************************************************
* 
*		Type		:	Signalement d'un attente reset par watchdog
*		
*		commentaire	:	
*
*		Entrée		:	
*		Sortie		:	
*						
*                                
*****************************************************************************/
void Reset_Watchdog();

#endif



