#include "style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "path.h"
#include "dosutil.h"
#include "sutil.h"

#define EMPTY -1
#define VALID_CHARS "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890~`!@#$%^&()-_{}*?'"

#define MAXSTACK 256     /* small character stack */

/* *** The Stack *** */

static struct {             /* main adt for a stack */
     int  top;              /* current top of stack */
     char val[MAXSTACK];    /* the stack itself */
     } stack;

static char pathbuf[_MAX_PATH + 8]; /* temporay space put out here to */
                                    /* spare program's stack */

/* A utility to convert a relative pathname to an absolute pathname.
 * It supports '.' and '..' constructs, but is not a complete filename 
 * validator - the relative path need not exist.  
 * A NULL pointer is returned for the following errors:
 *      1) An invalid drive letter is referenced.        
 *      2) An illegal construct is detected.
 *      3) An illegal filename symbol is found.
 * An absolute pathname which exceeds the MS DOS maximum will be truncated
 * to the maximum.       
 * If abspathp is input as NULL, the routine allocates maximum storage for it
 * using "malloc" - it should be freed using "free". 
 * This utility returns a pointer to the absolute path.
 *
 * Copyright (c) 1987, 1988, 1989, 1990 by Renaissance Computing, Inc.
 * Created by Jamie O'Connell 87.12.21
 *
 * Modified 89.10.12 by Jamie - to special case the root directory.
 * Modified 89.10.31 by Jamie - to not append terminating backslash.
 * Modified 89.11.03 by Jamie - to ensure max path length is not exceeded.
 * Last Modified 90.03.28 by Jamie - to correctly handle ".ext" type names.
 */

static char   *Compress( char *fpath );
static void    emptystk( void );
static void    push( char );
static BOOLEAN stkempty( void );
static char   *dumpstk( void );
static int     pop( void );
static int     top( void );

char *AbsPath( char *abspathp,  /* (Input - Output) absolute pathname      */
               char *relpathp ) {/* (Input) - relative or absolute pathname */
     char *bufp = pathbuf;
     size_t slen;
     
     if (relpathp == NULL)
        return NULL;
        
     RTrim(relpathp);                 /* Remove trailing spaces */
     
     if (abspathp != NULL)
         *abspathp = NULCHR;          /* set to nul string */
         
     bufp = _getcwd( bufp, MAX_PATH );       /* get the current dir */
      
     if (*relpathp == BSLASH) {       /* got root path on current drive */ 
          pathbuf[2] = NULCHR;        /* terminate string after drive spec */
          bufp = strcat( bufp, relpathp ); /* append root path */
          }
     else if (relpathp[1] == COLON) {      /* have drive */
          if (relpathp[2] == BSLASH)       /* have absolute pathname */
               bufp = strcpy( bufp, relpathp );
          else {                           /* get current dir on drive */
               if (!GetCurDir_( *relpathp, bufp ))
                    return( NULL );         /* invalid drive */
               bufp = CatPath( bufp, &relpathp[2] );/* tack on dir */
               }
          }
     else         /* assume it's a relative path - bufp = current dir */
          bufp = CatPath( bufp, relpathp );
 
     bufp = Compress( _strupr( bufp )); /* all uppercase */
     if (bufp == NULL)                 /* a problem detected */
          return( NULL );
     
     slen = strlen(bufp);

     if (slen >= MAX_PATH) {
        bufp[MAX_PATH] = NULCHR;   /* truncate */
        slen = MAX_PATH - 1;
        }
              
     if (abspathp == NULL)         /* allocate storage for return string */
         abspathp = (char *)malloc(slen+1);
         
     strcpy(abspathp, bufp);         
     return( abspathp );
     }

/* ================================================================ */

char *Compress( char *svp ) {   /* ptr to the begining of string */
     int c;
     char *p;                        /* ptr to the allocated string */
   
     c = NULCHR;
     p = svp;           
   
     emptystk();               /* initialize */
     push( *p++ );              /* push drive letter and ... */
     push( *p++ );              /* colon */
   
     if (*p == BSLASH)
          push( *p++ );                 /* push backslash */
     else push( BSLASH );               /* put one in anyway */

     for ( ; *p != NULCHR; ++p) {
          if (*p == BSLASH) {           /* *** Handle "\" *** */
               if (top() == BSLASH)     /* top () shows stack without pop */
                    return( NULL );     /* no good => "\\" */
               else if (top() == DOT) { /* ".\" <= need more info */
		    pop();              /* remove to look backwards */
	            if (top() != BSLASH) { /* if "\" just leave it */
		         push( DOT );    /* "x.\" put dot back in */
                         push( BSLASH ); /* push "\" on stack */
	                 }
                    }
	       else push( BSLASH );     /* just push "\" on top of stack */
               }
          else if (*p == DOT) {           /* *** Handle "." *** */
	       if (top() == DOT) {       /* ".." */
		    pop();                /* chuck it */
	            if (pop() != BSLASH)
                         return( NULL ); /* "x.." is no good in a name */
                    for (c = pop(); !(c == BSLASH || c == EMPTY); c = pop())
			                ;               /* back up one dir */
                    if (c == EMPTY)
                         return( NULL ); /* no good */
                    }
               else push( DOT );         /* save it */
               }
          else if (strchr( VALID_CHARS, *p ) != NULL)
               push( *p );              /* a valid char */
          else return( NULL );          /* an invalid char */
          }                             /* *** End of loop *** */

     if (top() == DOT) {                 /* ending "." look further */
          pop();                         /* remove to look backwards */
          if (top() == BSLASH)
	       pop();                    /* chuck "\" */
          else if (top() != COLON)       /* "C:." => "C:" */
	       push( DOT );              /* "x." => put dot back in */
          }
     
     if (top() == COLON)       
          push( BSLASH );       /* special case the root dir */
     
     push( NULCHR );             /* delimit end of string */
     strcpy( svp, dumpstk() );
   
     return( svp );
     }

/* ====================================================================== */

/* this set of routines defines the stack abstract data type and the
 * operations associated with it.  This particular stack is a small
 * array of characters.
 */

/* *** The Operations *** */

void emptystk( void ) {               /* empty stack operation */
     stack.top = EMPTY;
     return;
     }
   
/* ******************************************************************** */
   
BOOLEAN stkempty( void ) {                        /* is stack empty */
     return( stack.top == EMPTY );
     }

/* ******************************************************************** */
   
void push( char c ) {                    /* push the char on to the stack */
     if (stack.top < MAXSTACK - 1)
          stack.val[++stack.top] = c;
     return;
     }
   
/* ******************************************************************** */
   
int pop( void ) {
    if (stack.top == EMPTY)                 
         return( EMPTY );
    else return( stack.val[stack.top--] ); /* decrement after pop */
    }
   
/* ******************************************************************** */
/* return the value at the top of the stack */

int top( void ) {
    if (stack.top == EMPTY)                 
         return( EMPTY );
    else return( stack.val[stack.top] );
    }

/* ******************************************************************** */
/* return the address of the stack values */   
char *dumpstk( void ) {
     return( &stack.val[0] );
     }
   
