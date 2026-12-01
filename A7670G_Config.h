/* A7670G : revision du 15/11/2026, base validee en essai 65 heures.
 * La recuperation PEN automatique reste desactivee par defaut.
 * La commande HTTP de recuperation manuelle reste disponible. */

#ifndef A7670G_CONFIG_H
#define A7670G_CONFIG_H

/* Reglages du cablage REEL, a valider avant montage. */
/* Porteuse CC-MCore-A7670G-LABE demarre normalement seule. */
#define A7670G_AUTOSTART 1

/* 0: NE PAS pulser P/R; 1: autorise une impulsion active-bas si STA reste bas. */
#define A7670G_USE_PR_PULSE 0

/* Mode de recuperation via PEN: 1 = utilise RA0/PEN sur erreur critique.
 * ATTENTION: PEN=0 laisse 1.7V mesure sur le module; PAS un cold boot prouve. */
 /* avant debug #define A7670G_USE_PEN_RECOVERY 1 */
#define A7670G_USE_PEN_RECOVERY 0

/* Nouvelle securite, independante de la commande manuelle :
 * 0 = surveillance seule, 1 = coupure PEN en cas de silence AT confirme.
 * IMPORTANT : activer seulement apres validation des compteurs HTTP. */
#define A7670G_AUTO_RECOVERY 1


#define A7670G_HEALTH_GRACE_SECONDS 180UL
#define A7670G_HEALTH_SILENCE_SECONDS 600UL
#define A7670G_HEALTH_RETRY_SECONDS 3600UL

//raccouci de tempo pour debug
//#define A7670G_HEALTH_GRACE_SECONDS 30UL
//#define A7670G_HEALTH_SILENCE_SECONDS 60UL
//#define A7670G_HEALTH_RETRY_SECONDS 180UL



/* Redemarrage preventif toutes les 24h: desactive pour limiter les coupures flash. */
#define A7670G_DAILY_POWER_CYCLE 0

/* Delais en secondes; Gsm_Timer() doit etre appelee chaque seconde. */
#define A7670G_PEN_OFF_SECONDS 60
#define A7670G_BOOT_WAIT_SECONDS 30
#define A7670G_PR_PULSE_SECONDS 1

/* 25/11/2026 - pulse RB13 130 ms apres PEN (TickGet, non bloquant). */
/* Delai experimental PEN -> RB13 ; verifier VBAT au scope. */
#define A7670G_PWRKEY_START_DELAY_MS  20
#define A7670G_PWRKEY_HOLD_LOW_MS     130
#define A7670G_PWRKEY_RELEASE_WAIT_MS 20

/* DTR=0 force l'etat reveille si AT+CSCLK=0 aussi configure. */
#define A7670G_DTR_LOW 1
#define A7670G_SIM_ABSENT 0
#endif
