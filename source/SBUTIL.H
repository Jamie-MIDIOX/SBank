/* SBUTIL.H - Definitions for Module */
/* Jamie O'Connell - 91.01.16 */

#ifndef SBUTIL_H
#define SBUTIL_H

#define QUIT  -1
#define NO     0
#define YES    1
#define REST   2
#define PREV   3

#define ESC    0x1B

/* HITLIST - an array of true-false indicators, indicating list membership */
	
typedef struct {   
        char   spec[9];   /* store current spec for match */
        FILEINFO *fi;     /* we store this here too */
	USHORT next;      /* Used for the NextInst routines */
        USHORT hlen;      /* length of list */
	BYTE   *hlst;     /* pointer to the array */
        } HITLIST;

extern BOOLEAN  Match( char *pat, char *targ);
/* extern short    AnsYN(char* prompt); */
extern HITLIST *CreateHitList( FILEINFO *fbnk );
extern void     DestroyHitList( HITLIST *hl );
extern BOOLEAN  BuildHitList( HITLIST *hl, char *ispec );
extern BOOLEAN  FirstInst( HITLIST *hl, char *ispec, char *iname );
extern BOOLEAN  NextInst( HITLIST *hl, char *iname );
extern char    *StrFill( char *s, int c, USHORT len );
extern char    *FillNm( char *s );
extern char    *MakeName( char *path, char *nm );
extern USHORT   Locate( char **nm, USHORT nr, char *pat );
extern void     ExpandFName( char *path, char *nm, char *ext );

#endif
