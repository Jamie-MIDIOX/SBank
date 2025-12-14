#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <ctype.h>
#include <io.h>
#include <malloc.h>
#include <string.h>
#include "style.h"
#include "sbfutil.h"
#include "sbutil.h"

/* Utility routines for SBANK */
/* Created 91.01.16 by Jamie O'Connell (NADD) */
/* Copyright (c) 1991 by Jamie O'Connell */

/* Modified 930702 by JWO - Added FillNm */


/* ///////////////////////////////////////////////////////////////////// */
/* FillNm: Make into legal DOS FileNm                                    */

static char DOSChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnop"
                         "qrstuvwxyz0123456789_^$~!#%&-{}()@'`";

char *FillNm( char *nm ) {
    short len;
    short ii;
    
    len = strlen(nm);
    for (ii = 0; ii < len; ++ii) {
       if (strchr(DOSChars, nm[ii]) == NULL)
           nm[ii] = '_'; // change to underscore
       }
    return nm;    
    }

/* ///////////////////////////////////////////////////////////////////// */
/*   Match: Match the string pat to targ.  pat may include the DOS  */
/*          wildcard characters '*' and '?'. */

BOOLEAN Match( char *pat, char *targ) {
     USHORT ii;
     
     if (targ == NULL || *targ == NULCHR)
         return FALSE;
     
     for (ii = 0; ii < strlen( targ )+1; ++ii) {
          switch( pat[ii] ) { 
             case '*':         /* rest of string matches */
                return( TRUE );
             case '?':         /* this char matches */
                break;
             default:
                if ( toupper( pat[ii] ) != toupper( targ[ii] ))
                    return( FALSE );
                }
          }
     return( TRUE );
     }
             
/* ///////////////////////////////////////////////////////////////////// */
/*       Locate: Locate the string, "pat" in array of names  */
/*          wildcard characters '*' and '?'.                 */

USHORT Locate( char **nm, USHORT nr, char *pat ) {
     USHORT ii;
     
     for (ii = 0; ii < nr; ++ii) {
          if (Match( pat, nm[ii] ))
               return( ii );
          }
     return( (USHORT)-1 ); // not found
     }

/* ///////////////////////////////////////////////////////////////////// */
/* Allocate space for a hit list array */

HITLIST *CreateHitList( FILEINFO *fp ) {
     HITLIST *hlp = NULL;
     
     hlp = (HITLIST *)calloc( 1, sizeof( HITLIST ));
     if (hlp == NULL) {
         strcpy( fp->emsg, "Could not obtain storage: HITLIST header.\n" );  
          return( NULL );
          }
     hlp->next = 0;
     StrFill( hlp->spec, 0, 8 );
     hlp->fi   = fp;
     hlp->hlen = fp->nrname;
     hlp->hlst = (BYTE *)calloc( fp->nrname, sizeof( BYTE ));
     if (hlp->hlst == NULL) 
     strcpy( fp->emsg, "Could not obtain storage: HITLIST array.\n" );  
     return( hlp );
     }
   
/* ///////////////////////////////////////////////////////////////////// */  
void DestroyHitList( HITLIST *hlp ) {

     free( hlp->hlst );
     free( hlp );
     return;
     }
     
/* ///////////////////////////////////////////////////////////////////// */  
/* Build a true-false array af matches for instrument name */
     
BOOLEAN BuildHitList( HITLIST *hlp, char *ispec ) {
     USHORT ii;
     FILEINFO *fp = hlp->fi;
     BOOLEAN  have1 = FALSE;
     
     for( ii = 0; ii < fp->nrname; ++ii ) {
          if (Match( ispec, fp->name[ii] )) {
               hlp->hlst[ii] = 1;
               have1 = TRUE;
               }
          }
     return( have1 );
     }
     
/* ///////////////////////////////////////////////////////////////////// */  
/* Fill a string with a specified char */

char *StrFill( char *s, int c, USHORT len ) {
     USHORT ii;
     
     for (ii = 0; ii < len; ++ii)
          s[ii] = c;      
     s[len] = '\0'; /* put in trailing NUL */
     
     return( s );
     }
     
/* ///////////////////////////////////////////////////////////////////// */  
/* strip off name portion of path name */
     
char *MakeName( char *path, char *nm ) {
     char *s;
     char *p;
     USHORT len;
     
     if ((s = strrchr( path, '\\' )) == NULL)
          s = path;
     else s++;
     if ((p = strchr( s, '.' )) == NULL)
          len = strlen( s );
     else len = p-s;
     if (nm != NULL)
          strncpy( StrFill( nm, 0, NAMLEN-1 ), s, len );

     return( nm );
     }
/* ///////////////////////////////////////////////////////////////////// */  
/* strip off name and extension portions of path name */
     
void ExpandFName( char *path, char *nm, char *ext ) {
     char *n;
     char *p;
     USHORT len;
     
     if ((n = strrchr( path, '\\' )) == NULL)
          n = path;
     else n++;
     if ((p = strchr( n, '.' )) == NULL)
          len = strlen( n );
     else len = p-n;
     if (nm != NULL)
          strncpy( nm, n, len );
     if (ext != NULL) {
     if (p != NULL)
               strcpy( ext, p+1 );
          else *ext = NULCHR;
          }
     return;
     }

/* ///////////////////////////////////////////////////////////////////// */   
BOOLEAN  FirstInst( HITLIST *hl, char *ispec, char *iname ) {
     strcpy( hl->spec, ispec ); /* save this for later */
     hl->next = 0;
     return( NextInst( hl, iname ) );
     }

/* ///////////////////////////////////////////////////////////////////// */  
BOOLEAN  NextInst( HITLIST *hl, char *iname ) {
     FILEINFO *fp = hl->fi;
     USHORT    ii;
     
     for( ii = hl->next; ii < fp->nrname; ++ii ) {
     if (Match( hl->spec, fp->name[ii] )) {
               hl->hlst[ii] = 0x01;
          hl->next = ii+1;
               fp->curidx = ii;
          strcpy( iname, fp->name[ii] );
          return( TRUE );
               }
          }
     
     return( FALSE );
     }
     