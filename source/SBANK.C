#include "style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "path.h"
#include "dosutil.h"
#include "sbank.h"
#include "ibk.h"
#include "bnk.h"
#include "sbfutil.h"
#include "sbfio.h"
#include "sbutil.h"
#include "sbopr.h"

#define VERSION "1.60"

/* Copyright (c) 1991-2026 by Jamie O'Connell */
/* Originally Designed and Written 91.01.13 by Jamie O'Connell */

/* 
/////////////////////////////////////////////////////////////////////////////
//
// SBANK is a utility to manage SoundBlaster and Adlib instrument files and
// sound banks.  It will translate between .INS, .SBI, .BNK, and .IBK files.
// In addition, it will report instrument names stored in bank files.
//
//
//     Usage: SBANK BankFile [-AUMDLVSXTQ$?] [BankFile|Instrument...]
//
//     Bankfile     is the name or path of a BNK or IBK instrument
//                  bankfile.  It will be created if appropriate.
//
//     Instrument   is the name of an instrument or the name or path of
//                  a .INS or .SBI instrument file.  
//
//
// Options:  
//     Option letters are case insensitive and may be preceeded by 
//     either - or /.  They specify the operations to perform.
//
//     -A     append the specified instruments (INS or SBI files) to the
//            named bank file.  Wildcards (* and ?) may be used to select
//            the instrument files.  The bank file is created if it does 
//            not exist.  Duplicate instrument names in the bank file are
//            not updated unless the -U option also appears.
//
//     -U     update the specified existing instruments in the named bank 
//            file.  Wildcards are allowed.  Specified instruments which
//            do not exist are not added unless the -A option also appears.
//
//     -M     move the specified instruments to the named bank file.
//            After a sucessful move, the instrument file is deleted.
//            -M implies both Append and Update wildcards are allowed.
//
//     -D     delete and discard the named instruments from the bank file.
//            This can be used with the -X option to remove an instrument
//            from a bank file.
//
//     -X     extract the named instruments from the bank file.  The type
//            of instrument file to create is determined from the filename
//            suffix.  
//
//     -F     Find and list duplicate instruments in a Bank file or between
//            files.  Names are ignored -- only parameters are compared.
//            (not implemented)
//
//     -L     List the instrument names in a single column.  This option
//            can be used to provide input to various command line filters.
//
//     -V     List the names of the instruments contained in the bank file.
//            The instruments are formatted eight names to a line in the
//            same order they are encountered in the bank file.  For a BNK
//            file, they will be sorted alphabetically; for a IBK bank,
//            they are presented in the order they were appended.  This is
//            also the order of increasing MIDI program change numbers.
//          
//     -S     Show parameters
//          
//     -T     translate from one file type to another.  For this option the
//            first named file is the source and the second is the target.
//            This is the only option that will operate between instrument
//            files as well as between bank files.  If the source file is
//            a BNK containing more instruments than will fit in the target
//            IBK bank, an interactive query mode is entered, allowing the 
//            selection of instruments.  The limit for an IBK bank file is 
//            128 instruments:  one for each possible MIDI program change.  
//
//     -I FName   Used with translate to specify an instrument file list.
//
//     -?     display brief help information.
//
//////////////////////////////////////////////////////////////////////////////
*/

char usage[] = "Usage: SBANK [-AUMDXLVSTI?] FileSpec [NameSpec...]";
char banner[] = "SBANK " VERSION CPNOTICE;

char dftspec[] = "*";

/* Static */

static void   DsUsage( void );

BOOLEAN isSwitch( char *argp ) {
/* is 1st char '/' or '-'? */
     return( *argp == '/' || *argp == '-' );
     }
     
void main( int argc, char *argv[] ) {
	 USHORT   ii;
     short    ret;
     USHORT   num = 0;
     USHORT   nspec = 0;
     USHORT   oprs = 0;        /* composite collection of operations */
     UNS      attr = NORMALF;     
     BOOLEAN  havefile = FALSE;
     BOOLEAN  haveinst = FALSE;     
     BOOLEAN  havebnk = FALSE;
     BOOLEAN  havespc = FALSE;
     BOOLEAN  got1 = FALSE;
     HITLIST  *hlp = NULL;
     
     static   char    *specname[MAXSRC];
     static   char     bankspec[MAX_PATH]; /* static to save stack space */
     static   char     othrspec[MAX_PATH];
     static   char     fspec[MAX_PATH];
     static   char     dirp[MAX_PATH];     
     static   char     fname[FULNAME];
     static   char     filep[FULNAME];     
     static   char     ispec[FULNAME];          
     static   char     sname[FULNAME];
     static   char     tname[FULNAME];
     static   char     sibuf[IBUFSIZE];
     static   char     subuf[IBUFSIZE];     
     static   char     tibuf[IBUFSIZE];
     static   char     tubuf[IBUFSIZE];     
     static   char     ext[MAX_EXT];     
     static   char     msgbuf[128];
     static   char     ctrlarg[20];
     static   FILEINFO fbnk = { 0, O_BINARY, FALSE, FALSE, UNKNOWN, msgbuf,
                   NULL, NULL, NULL, subuf, sibuf, sname, 0, 0, NULL };
     static   FILEINFO foth = { 0, O_BINARY|O_RDWR|O_CREAT, FALSE, FALSE,
                   UNKNOWN, msgbuf, NULL, NULL, NULL, tubuf, tibuf, tname, 
                   0, 0, NULL };     
     static   FILEINFO lsf = { 0, O_BINARY|O_RDONLY, FALSE, FALSE, LISTFILE,
                   msgbuf, NULL, NULL, NULL, NULL, NULL, NULL, 0, 0, NULL };
     char     *ctrlargp = ctrlarg;
     void     *ffbp;   /* used to find files */

     fprintf( stderr, "%s\n\n", banner );  /* put on stderr so it */
                                           /* doesn't clog filters */
     fbnk.path = bankspec;
     foth.path = othrspec;     
     
/* Process the arguments */

	 for (ii = 1; ii < (USHORT)argc; ++ii) { /* ARG 0 is the command name */
          if (!isSwitch( argv[ii] )) { /* should be path */
               if (havebnk) 
                    specname[nspec++] = argv[ii];
               else {       
                    if (AbsPath( fbnk.path, argv[ii] ) == NULL) {
                         fprintf( stderr,
                              "Invalid path: %s\n   %s\n", argv [ii],
                              usage );
                         exit( 1 );
                         }
                    havebnk = TRUE;
                    }
               }
          else {                     /* treat as control arg switch */
               ctrlargp = _strupr( strcpy( ctrlargp, argv [ii] ));
               while (*(++ctrlargp)) { /* look at next char (1st is sw) */
                    switch (*ctrlargp) {
                    case '/':    /* ignore the switch delimiter */
                         break;
                    case 'A':    /* Append */
                         fbnk.mode |= O_CREAT|O_RDWR;
                         oprs |= APPEND;
                         break;
                    case 'U':    /* Update */
                         fbnk.mode |= O_RDWR;                       
                         oprs |= UPDATE;
                         break;
                    case 'M':    /* Move */
                         fbnk.mode |= O_CREAT|O_RDWR;                       
                         oprs |= MOVE | APPEND | UPDATE;
                         break;
                    case 'D':    /* del */
                         fbnk.mode |= O_RDWR;                               
                         oprs |= DEL;
                         break;
//   				case 'F':	 /* Find - Not implemented */
//						 fbnk.mode |= O_RDONLY;
//						 oprs |= FIND;
//						 break;
                    case 'L':    /* List */
                         fbnk.mode |= O_RDONLY;
                         oprs |= LIST;
                         break;
                    case 'V':    /* View */
                         fbnk.mode |= O_RDONLY;
                         oprs |= VIEW;
                         break;
                    case 'S':    /* Show */
                         fbnk.mode |= O_RDONLY;
                         oprs |= SHOW;
                         break;
                    case 'X':    /* Extract */
                         fbnk.mode |= O_RDONLY;                     
                         oprs |= XTRACT;
                         break;
                    case 'T':    /* Translate */
                         fbnk.mode |= O_RDONLY;                     
                         oprs |= TRANS;
                         break;
                    case 'I':    /* Include instrument list */
                         fbnk.mode |= O_RDONLY;                     
                         oprs |= TRANS | INCL;
						 if (ii < (USHORT)argc) { // get file neame
                              if (AbsPath( dirp, argv[++ii] ) == NULL) {
                                   fprintf( stderr,
                                        "Invalid path: %s\n   %s\n", 
                                        argv [ii], usage );
                                   exit( 1 );
                                   }
                              lsf.path = dirp;
                              }
                         else { // not enough args
                              fprintf( stderr, "Missing instrument list.\n" );
                              exit( 1 );
                              }
                         break;
                    case 'H':    /* Help */                         
                    case '?':    /* ditto */
                         DsUsage();
                         exit( 0 ); /* leave now */
                    default:
                         fprintf( stderr,
                              "Invalid argument: %s\n   %s\n", argv [ii],
                              usage );
                         exit( 1 );
                         }
                    }
               }
          }

/* All args and switches have been parsed */

     if (!oprs) { /* No Operations specified */
          fprintf( stderr, "No operation specified.\n   %s\n", usage );
          exit( 1 );
          }

     if (!havebnk) {
          fprintf( stderr, "No IBK or BNK name supplied.\n   %s\n", usage );
          exit( 1 );
          }
          
     if (nspec == 0) {    /* the only exceptions */
          if ((oprs & VIEW) | (oprs & LIST) | (oprs & SHOW))
               specname[nspec++] = dftspec;
          else {
               fprintf( stderr, "No Instruments specified.\n   %s\n", usage );
               exit( 1 );
               }
          }
                  
     if (InitFile( &fbnk ) != 0) {
          fputs( fbnk.emsg, stderr );
          Cleanup( &fbnk );
          exit( 1 );
          }

     if (GetNames( &fbnk ) != 0) {
          fputs( fbnk.emsg, stderr );
          Cleanup( &fbnk );
          exit( 1 );
          }
     
     /* *** TRANSLATE *** */
     
     if (oprs & TRANS) { 
          if (AbsPath( foth.path, specname[0] ) == NULL) {
               fprintf( stderr, "Invalid path: %s\n", specname[0] );
               Cleanup( &fbnk );
               exit( 1 );
               }
          ret = InitFile( &foth );
          if (!ret) {   /* everything's ok */
               ret = GetNames( &foth ); /* fill in ptrs regardless */
               if (!ret) {
                    if (fbnk.ftype & ISBANK) 
                         ret = TransBank( &foth, &fbnk, oprs, &lsf );
                    else ret = TransFile( &foth, &fbnk );
                    }
               }
          if (ret)      /* failed */
               fputs( msgbuf, stderr );
          else fprintf( stdout, "%s => %s\n", fbnk.path, foth.path );
          Cleanup( &fbnk );
          Cleanup( &foth );
          if (ret == ERROR) {
               if (foth.create) /* remove file we created */
                    remove( foth.path );
               exit( 1 );
               }
          exit( 0 ); /* we're done no matter what */
          }
     
     /* *** APPEND - MOVE - UPDATE       *** */   
     
     if ((oprs & APPEND) | (oprs & MOVE) | (oprs & UPDATE)) {
          got1 = FALSE;
          for (ii = 0; ii < nspec; ++ii) {
               if (AbsPath( fspec, specname[ii] ) == NULL) {
                    fprintf( stderr, "Invalid path: %s\n", specname[ii] );
                    Cleanup( &fbnk );
                    exit( 1 );
                    }
               ExpandPath( fspec, dirp, filep );        
               if ((ffbp = FindFirst_( fspec, &attr, fname )) != NULL ) {
                    havefile = TRUE;
                    got1 = TRUE;
                    while (havefile) {  /* Loop through files */ 
                         strcpy( foth.path, dirp );     
                         CatPath( foth.path, fname );
                         attr = NORMALF;         
                         StrFill( fname, 0, NAMLEN-1 );
                         if (DoBankUpd( &fbnk, &foth, oprs ) == 0) 
                              havefile = FindNext_( ffbp, &attr, fname );
                         else {
                              fputs( msgbuf, stderr );  
                              havefile = FALSE;
                              Cleanup( &fbnk );
                              if (fbnk.create) /* remove file we created */
                                   remove( fbnk.path );
                              ii = nspec; /* jump out of loop */
                              }
                         }
                    }
               }
          if (!got1) { /* see if we got any */
               if (fbnk.create && fbnk.nrname == 0)
                    remove( fbnk.path );                
               fprintf( stderr, 
                    "No instrument files match specification(s)\n" );
               }
          }
     
     /* *** EXTRACT *** */        
     
     else if (oprs & XTRACT) {
          got1 = FALSE;
          for (ii = 0; ii < nspec; ++ii) {
               if (AbsPath( fspec, specname[ii] ) == NULL) {
                    fprintf( stderr, "Invalid path: %s\n", specname[ii] );
                    Cleanup( &fbnk );
                    exit( 1 );
                    }
               if ((hlp = CreateHitList( &fbnk )) == NULL) {
                    fputs( fbnk.emsg, stderr );
                    Cleanup( &fbnk );
                    exit( 1 );
                    }
               ExpandPath( fspec, dirp, filep );
               ExpandFName( fspec, ispec, ext );
               haveinst = FirstInst( hlp, ispec, foth.curnm );
               while (haveinst) {
                    got1 = TRUE;
                    BuildPath( foth.path, dirp, FillNm(foth.curnm), ext );
                    if (DoExtract( &fbnk, &foth, oprs ) == 0) 
                         haveinst = NextInst( hlp, foth.curnm );
                    else {
                         fputs( msgbuf, stderr );                           
                         haveinst = FALSE;
                         if (foth.create) /* remove file we created */
                              remove( foth.path );
                         }
                    }
               if (oprs & DEL) 
                    DelFromBank( hlp );                   
               DestroyHitList( hlp );
               }
          if (!got1)
               fputs( "No Instruments match specification(s).\n", stderr );
          }
     
     /* *** DELETE - LIST - VIEW *** */   
     
     else if ((oprs & DEL) | (oprs & LIST) | (oprs & VIEW) | (oprs & SHOW)) {
          if ((hlp = CreateHitList( &fbnk )) == NULL) {
               fputs( fbnk.emsg, stderr );
               Cleanup( &fbnk );
               exit( 1 );
               }
          got1 = FALSE;
          for (ii = 0; ii < nspec; ++ii) 
               got1 |= BuildHitList( hlp, specname[ii] );
          if (!got1) 
               fputs( "No instruments match specification(s).\n", stderr );
          else if (oprs & DEL )
               DelFromBank( hlp );

          if (oprs & SHOW)              /* do the following anyway */
               ShowParam( hlp );          
          else if (oprs & LIST)
               ListBank( hlp );
          else if (oprs & VIEW) 
               ViewBank( hlp );
          DestroyHitList( hlp );
          }
     
     Cleanup( &fbnk );
     Cleanup( &foth );
     exit( 0 );
     }

/* ===================================================================== */

void DsUsage( void ) {
     fprintf( stdout, "%s\n\n", usage );
     fprintf( stdout,
          "FileSpec    The Bank (BNK or IBK) or Instrument (INS or\n"
          "            SBI) file path name.\n"
          "NameSpec    The Bank or Instrument file or name.\n"            
          "            The NameSpec may include wildcards (* or ?).\n\n"
          "Options (case-insensitive and may be preceeded by - or /):\n"
          "  -A   =>   Append instruments to the named bank file.\n"
          "  -U   =>   Update instruments in the named bank file.\n"
          "  -M   =>   Move instruments to the named bank file.\n"
          "  -D   =>   Delete instruments from the bank file.\n"
// ***	  "  -F   =>   Find and list duplicates in a bank file.\n"
          "  -L   =>   List the instruments in the bank file.\n"
          "  -V   =>   List the instruments formatted 8 to a line.\n" 
          "  -S   =>   Show the parameters for the named instrument(s).\n"
          "  -X   =>   Extract from the bank into an instrument file.\n" 
          "  -T   =>   Translate one bank or file type to another.\n"
          "  -I FName  Used with translate to specify instrument list.\n"
          "  -?   =>   Display this text.\n" );
     return;
     }
     
     
