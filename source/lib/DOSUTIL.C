#include <stdio.h>
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include <sys\types.h>
#include <sys\stat.h>
#include "style.h"
#include "path.h"
#include "dosutil.h"

/* Various DOS specific utilities */
/* Copyright (c) 1991 by Renaissance Computing, Inc. */
/* Modified 90.01.23 by Jamie O'Connell - to put underscores after */
/*      FindFirst and FindNext to prevent name collisions with TURBO */
/*      (the linker is case insensitive by default) */

union REGS inregs;   /* Registers in */
union REGS outregs;  /* Registers out */


/* The routine mallocs and returns the find_t structure as a void * for use */
/* in the following call to find next - or NULL if an error occurs */
			 
void *FindFirst_( char *dirp,  /* (In) - directory to look in (with *.*) */
                  UNS  *attr,  /* (Out) - type of entry name found */
	          char *fname ) { /* (Out) - entry name found */
     BRANCH *branchp; 		/* pointer to branch */
     
     *fname = NULCHR;
     *attr = 0;
     
   /* allocate some storage */
   
     if ((branchp = malloc( sizeof( BRANCH ))) == NULL)
	  return (NULL); /* can't continue */

     if (_dos_findfirst( dirp, ANYFILE, branchp ) != 0) {/* a problem */
          free( branchp );
	  return( NULL ); /* can't continue */	
          }
     
     *attr = branchp->attrib;
     strcpy( fname, branchp->name );
     
     return( (void *) branchp );
     }

/* ====================================================================== */

BOOLEAN  FindNext_(void *buffp, /* (In) Ptr to the find_t struct */ 
		   UNS  *attr,  /* (Out) - type of entry name found */
                   char *fname) {/* (Out) - entry name found */
     BRANCH *branchp;
      
     branchp = (BRANCH *) buffp;
     *fname = NULCHR;
     *attr = 0;
      
     if (_dos_findnext( branchp ) != 0) { /* get next entry */	
          free( buffp );
	  buffp = NULL;
	  return( FALSE ); /* can't continue */	
          }
     
     *attr = branchp->attrib;
     strcpy( fname, branchp->name );
     
     return( TRUE );
     }

/* ====================================================================== */
/* ChangeDir - does the DOS change directory - on drive - function */

extern BOOLEAN ChangeDir( char *path ) {
     if (chdir( path ) != 0)
          return( FALSE );
  
     return( TRUE );
     }

/* ====================================================================== */
/* GetCwd_ - Gets current DOS directory - function */

extern char *GetCwd_( char *path ) {
     
     return( getcwd( path, MAX_PATH ));
     }

/* ====================================================================== */
/* GetDiskNum - Gets current DOS Disk Number: A = 0, B = 1... */

extern short GetDiskNum( void ) {
#if defined(__TURBOC__)              /* Borland */
     return( getdisk());
#else
     return( _getdrive()-1 );
#endif
     }

/* ====================================================================== */
/* SetDiskNum - Sets current DOS Disk Number: A = 0, B = 1... */

extern void SetDiskNum( short drv ) {
#if defined(__TURBOC__)              /* Borland */
     setdisk( drv );
#else
     _chdrive(drv+1);
#endif
     }

/* ====================================================================== */

extern BOOLEAN SetFAttr( char *path, UNS attr ) {
#ifdef __TURBOC__
     __asm {     
           mov  ah,0x43
           mov  al,0x01
           mov  cx,attr
           push ds
           lds  dx,path
           int  0x21
           pop  ds
           jnc  SetFARet
           }
     return( FALSE );
      
SetFARet:
     return( TRUE );

#else
    // Use MS RT func
    if (_dos_setfileattr(path, attr) != 0)
       return FALSE;
    return TRUE;
#endif
     }

/* ====================================================================== */

extern BOOLEAN GetCurDir_( char drive, char *fpath ) {
	static char dirpath[MAX_PATH];
        short drvnum;

        drvnum = toupper( drive ) - 'A' + 1; /* convert to number ("A" = 1) */
        __asm {
              push ds  
              mov ah,0x47                  /* get current dir - 47H */
              mov si,SEG    dirpath
              mov ds,si        
              mov si,OFFSET dirpath
              mov dx,drvnum
              int 0x21
              pop ds
              jc  GCDFail
              }
     
     /* Build full path */

        sprintf( fpath, "%c:\\%s", toupper( drive ), dirpath );
        return( TRUE );
GCDFail:
        return( FALSE );
        }

/* ====================================================================== */
/* deletes all files in current directory - BE CAREFUL!                   */

extern BOOLEAN DelFile( char drive ) {
     struct xfcb {
	    char xflag;
	    char res[5];
	    char attr;
	    char drv;
	    char fname[8];
	    char ext[3];
	    char rest[25];
            } XFCB;
	    
     short drvnum;

     drvnum = toupper( drive ) - 'A' + 1; /* convert to number ("A" = 1) */

     (BYTE)XFCB.xflag = 0x0ff;
     XFCB.attr = 0;
     XFCB.drv = (char)drvnum;
     strncpy( XFCB.fname, "????????", 8);
     strncpy( XFCB.ext, "???", 3);
     
     inregs.h.ah = 0x13;                 /* get current dir - 47H */
     inregs.x.dx = (unsigned)&XFCB;   /* stick offset in DX */
        
     intdos( &inregs, &outregs );
        
     if (outregs.h.al == 0x0FF)          /* Some Problem */
             return( FALSE );
        
     return( TRUE );
     }

/* ====================================================================== */
extern BOOLEAN FileExist( char *path ) {
     struct stat buff;
     short  rval = 0;
     
     rval = stat( path, &buff );
     if (rval == 0)
          return( TRUE );
     return( FALSE );
     }
