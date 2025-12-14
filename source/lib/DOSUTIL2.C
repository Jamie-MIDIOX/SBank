#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "style.h"
#include "path.h"
#include "sutil.h"

/* Copyright (c) 1991 by Renaissance Computing, Inc. */
   
/* function to create a pathname out of a dirname and an entryname
   it returns a pointer to the resulting pathname
*/
	
char   *CatPath( char *dirp, char *filep ) {
     if (strlen( filep ) > 0) { /* ensure there is something to tack on */
          if (*(dirp + (strlen( dirp )-1)) != BSLASH)
               strcat( dirp, "\\" ); /* append back slash if necessary */
          strcat( dirp, filep );
          }
   
     return( dirp );
     }

/* ================================================================== */
/* ExpandPath - This is a routine to split an entry name (file or dir) off 
 * of a path name.  "pathp" should point to a valid pathname on input. "dirp"
 * and "filep" should point to buffers in which to place the directory, and
 * entry name portions of the path.  The directory portion does not contain
 * the terminating backslash.  A pointer to the directory portion is returned
 * unless there is only one name.  In that case, dirp = '\0' and the file
 * portion is returned.      
 */
	 
char *ExpandPath( char *path, char *dirp, char *filep ) {
     char  *sep;
     char  *ret;
     size_t n;
     
     ret = dirp;
     sep = strrchr( path, BSLASH );      /* find last backslash */

     if (sep == NULL) {                  /* no slash at all => one name */
	  if (filep != NULL) { 
	       strcpy( filep, path );
               ret = filep;
               }
	  if (dirp != NULL)
	       *dirp = NULCHR;          /* no separate entry name */
          }
     else {
  	  if (dirp != NULL) {   /* copy everything up to \ (excluding) */
	      n = sep - path;
              if (n == 2 && path[1] == COLON) /* special case the root */
	          ++n;                         /* include backslash */
                  strncpy( dirp, path, n );
	          dirp[n] = NULCHR;  /* terminate -> strncpy doesn't */
              }
	  if (filep != NULL)
	       strcpy( filep, ++sep );     /* copy everything past \ */
          }
     
     return( ret );
     }
   
/* ====================================================================== */
/* Assembles a path name from components */

char *BuildPath( char *path, char *drvdir, char *fname, char *ext ) {
     char pext[5];
     char *p = pext;
     
     if (path == NULL)
	  return( NULL );
     *path = NULCHR;
     if (ext != NULL) {
	  if (*ext != '.')
	       *p++ = '.';
          strcpy( p, ext );
	  p = pext;          /* maybe backup */
          }
     else p = NULL;
     return( StrCatM( path, drvdir, "\\", fname, p, NULL ) );
     }
    
     