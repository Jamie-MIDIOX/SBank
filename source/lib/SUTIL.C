#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdarg.h>
#include "style.h"

/* Copyright (c) 1991 by Renaissance Computing, Inc. */
/* Designed & Written 1991 by Jamie O'Connell */

/* Various String Utilities */

/* LTrim: Strip leading whitespace from a string in a non-destructive */
/* fashion (returns a pointer to the first non-white space). */

char *LTrim( char *str ) {
     register char *p = str;
     
     while (isspace( *p ))
	  ++p;

     return( p );
     }

/* ///////////////////////////////////////////////////////////////////// */
/* RTrim: Strip white space from right side of string */
     
char *RTrim( char *str ) {
     register char *p;
     
     if (str != NULL && *str != NULCHR) {
        p = str + strlen( str ) - 1; /* point to end of string */
        while (p >= str && isspace( *p ))
	     --p;
        *(p+1) = NULCHR;             /* terminate it */
        }
     return( str );
     }

/* ///////////////////////////////////////////////////////////////////// */
/* Concatenate One or More strings together. Target must be large enough */
/* to contain all the strings.  A NULL argument terminates the list of   */
/* source strings: ex. StrCatM( mystr, "and ", "for ", "all ", NULL ); */
     
char *StrCatM( char *targ, char *src, ... ) {
     va_list ap;
     char *s = src;
     char *t = targ + strlen( targ );

     va_start( ap, src );
     while (s != NULL ) {
	  t = strcpy( t, s ) + strlen( s );
	  s = va_arg( ap, char * );
          }
     va_end( ap );

     return( targ );
     }
	  
     
     
     