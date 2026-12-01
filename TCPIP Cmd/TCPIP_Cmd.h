
/*********************************************************************
*		Variables
*********************************************************************/

typedef struct
{
	BOOL	ciredKey;
	
	char	reponse[1024];
	int		reponseEtat;
	
	char	type[32];
	char	cmd[32];
	
	unsigned char	argument[64];
	
	unsigned char	adrh;
	unsigned char	adrh_inc;
	unsigned char	adrl;
	
	char	trame[256];

	BOOL	utilise;	
}HTTP_REQUETE;

extern	HTTP_REQUETE	http_Requete;

/*********************************************************************
*
*	traitement des requetes pour les commandes DMX
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Dmx();

/*********************************************************************
*
*	traitement des requetes pour les commandes GateWay
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_GateWay();

/*********************************************************************
*
*	traitement des requetes pour les commandes d'entrée
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Entree();

/*********************************************************************
*
*	traitement des requetes pour les commandes de sortie
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Sortie();


/*********************************************************************
*
*	traitement des requetes pour les commandes systeme
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Systeme();

/*********************************************************************
*
*	traitement des requetes pour les commandes GSM
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_Gsm();

/*********************************************************************
*
*	traitement des requetes pour les commandes IR
*
*********************************************************************/
BOOL HTTPExecuteGet_Requete_IR();

