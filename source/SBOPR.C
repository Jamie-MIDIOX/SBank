#include "style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <io.h>
#include <fcntl.h>
#include <errno.h>
#include <sys\types.h>
#include <sys\stat.h>
#include "bnk.h"
#include "ibk.h"
#include "sbank.h"
#include "sbfutil.h"
#include "sbutil.h"
#include "sbfio.h"

/* Major Sub Modules for SBANK */
/* Created 91.01.16 by Jamie O'Connell (NADD) */
/* Copyright (c) 1991 by Jamie O'Connell */

/* Modified 92.06.28 JWO - New formatting of Parameters */

static void DelBNKInst( HITLIST *hp, USHORT ii );
static void DelIBKInst( HITLIST *hp, USHORT ii );
static char *PrcVoc(short n);

/* Translate a Bank from one type to another */

short TransBank( FILEINFO *targ, FILEINFO *src, USHORT oprs, FILEINFO *lsf ) {
     BOOLEAN got1 = FALSE;
     USHORT  nrname;
     char  **name;
    USHORT  ii;
     short   ret = 0;
     short (*getfunc)( FILEINFO *bnk, BYTE *buf );
     short (*putfunc)( FILEINFO *bnk, BYTE *buf, USHORT oprs );     
     
     if (!(targ->ftype & ISBANK)) {
          strcpy( src->emsg, "Source and target must both be bank files.\n" );
          return( -1 );
          }

     if (oprs & INCL) {
          ret = InitFile( lsf );
          if (!ret)    /* everything's ok */
               ret = GetNames( lsf ); /* fill in ptrs regardless */
          if (ret) {
               sprintf( src->emsg, "Error getting list file: %s.\n", 
                        lsf->path );
               return( -1 );
               }
          nrname = lsf->nrname;
          name   = lsf->name;
          }
     else { // use source names
          nrname = src->nrname;
          name   = src->name;
          }

     if (src->ftype == BNKFILE) 
          getfunc = GetBNKInst;
     else getfunc = GetIBKInst;
     
     if (targ->ftype == BNKFILE) 
          putfunc = PutBNKInst;
     else putfunc = PutIBKInst;
     
     for (ii = 0; ii < nrname; ++ii) {
          src->curidx = Locate( src->name, src->nrname, name[ii] );           
          if ( src->curidx != 0xFFFF ) { 
               got1 = TRUE;
               strcpy( StrFill( src->curnm, 0, NAMLEN-1 ), 
                       src->name[src->curidx] );
               strcpy( StrFill( targ->curnm, 0, NAMLEN-1 ), 
                       src->name[src->curidx] );                    
               if ((ret = getfunc( src, src->ibuf )) == 0)
                    ret = putfunc( targ, src->ibuf, APPEND|UPDATE );
               if (ret)
                    return( ret );
               fputs( targ->emsg, stdout );
               }
          }

     if (!got1)   // don't create empty file
          ret = -1;
          
     return( ret );
     }

/* ///////////////////////////////////////////////////////////////////// */

short TransFile( FILEINFO *targ, FILEINFO *src ) {
     short   ret = 0;
     
     if (targ->ftype & ISBANK) {
          strcpy( src->emsg, 
               "Source and target must both be instrument files.\n" );
          return( -1 );
          }
     if (src->ftype == INSFILE) 
          ret = GetINSInst( src, src->ibuf );
     else ret = GetSBIInst( src, src->ibuf );
     
     if (!ret) {
          strcpy( targ->curnm, src->curnm );
          if (targ->ftype == INSFILE) 
               ret = PutINSInst( targ, src->ibuf );
          else ret = PutSBIInst( targ, src->ibuf );
          }
     
     return( ret ); /* all done regardless */     
     }

/* ////////////////////////////////////////////////////////////////// */    

short DoBankUpd( FILEINFO *targ, FILEINFO *src, USHORT oprs ) {
    short    ret = 0;
     
     if (!(targ->ftype & ISBANK)) { 
          strcpy( targ->emsg, "Target must be a Bank File.\n" );
          return( -1 );
          }
     
     if (InitFile( src )) 
          return( -1 );
     
     if (src->ftype & ISBANK) { 
          strcpy( targ->emsg, "Operation not supported for Bank File.\n" );
          Cleanup( src );
          return( -1 );
          }
     
     MakeName( src->path, targ->curnm );
     strcpy( src->curnm, targ->curnm );
     
     if (src->ftype == INSFILE) 
          ret = GetINSInst( src, src->ibuf );
     else ret = GetSBIInst( src, src->ibuf );
     
     if (!ret) {
          if (targ->ftype == BNKFILE) 
               ret = PutBNKInst( targ, src->ibuf, oprs );
          else ret = PutIBKInst( targ, src->ibuf, oprs );
          if (!ret) {
               if (oprs & MOVE) /* get rid of the source file */
                    remove( src->path );                  
               fputs( targ->emsg, stdout );
               }
          }
     Cleanup( src );      
     return( ret );
     }

/* ////////////////////////////////////////////////////////////////// */      

short DoExtract( FILEINFO *src, FILEINFO *targ, USHORT oprs ) {
    short    ret = 0;
     
     if (!(src->ftype & ISBANK)) { 
          strcpy( src->emsg, "Source must be a Bank File.\n" );
          return( -1 );
          }
     
     if (InitFile( targ )) 
          return( -1 );
     
     if (targ->ftype & ISBANK) { 
          strcpy( src->emsg, "Extract to Bank File not supported.\n" );
          Cleanup( targ );
          return( -1 );
          }
     
     if (src->ftype == BNKFILE) 
          ret = GetBNKInst( src, src->ibuf );
     else ret = GetIBKInst( src, src->ibuf );
     
     if (!ret) {
          if (targ->ftype == INSFILE) 
               ret = PutINSInst( targ, src->ibuf );
          else ret = PutSBIInst( targ, src->ibuf );
          if (!ret) 
               fprintf( stdout, "%s", targ->emsg );
          }
     Cleanup( targ );     
     return( ret );
     }

/* ////////////////////////////////////////////////////////////////// */      

void ListBank( HITLIST *hlp ) { 
     FILEINFO *fip = hlp->fi;
    USHORT    ii;
     
     for (ii = 0; ii < fip->nrname; ++ii) {
          if (hlp->hlst[ii])   
               fprintf( stdout, "%s\n", fip->name[ii] );
          }
     return;
     }

/* ////////////////////////////////////////////////////////////////// */    

void ViewBank( HITLIST *hlp ) {
     FILEINFO *fip = hlp->fi;
    USHORT ii, nrdisp = 0;
     USHORT nCt = 0;
     int   c = ' ';
     
     fprintf( stdout, " File: %s\n\n", fip->path );
     
     for (ii = 0; ii < fip->nrname; ++ii) {
          if (hlp->hlst[ii]) {
               ++nCt;
               fprintf( stdout, " %-8s", fip->name[ii] );
               if ((++nrdisp)%8 == 0) 
                    c = '\n';
               else c = ' ';
               fputc( c, stdout );
               }
          }
     if (c == ' ')   /* close out line */   
          fputc( '\n', stdout );             
     
     fprintf( stdout, "\n Instruments Defined: %5d\n", nCt );
     if (fip->ftype & IBKFILE)
         fprintf( stdout, " IBK Bank Capacity:   %5d\n", IBKNRNAME );
     else if (fip->ftype & BNKFILE)
         fprintf( stdout, " Current Capacity:    %5d\n", 
                ((BNKHDR *)fip->fbuf)->nrEntry );
     return;
     }
     
     /* ////////////////////////////////////////////////////////////////// */

/* Some constants used for drawing */

static char HorzBar[] = "+--------------------------------+-"
                       "----------------------------------+\n";
static char SpcBar[]  = "|                                | "
                       "                                  |\n";
static char Head[]    = "| PATCH %4.3d: %-8s   CARRIER | "
                       "MODULATOR    %20s |\n";
static char L1[]      = "| ATTACK  DECAY  SUSLEV  RELEASE | "
                       "ATTACK  DECAY  SUSLEV  RELEASE    |\n";
static char L2[]      = "| LEVEL  ENVSCL  STNSND  FREQMUL | "
                       "LEVEL  ENVSCL  STNSND  FREQMUL FB |\n";
static char L3[]      = "|  KSL    TREM    VIB     WAVE   | "
                       " KSL   TREM   VIB   WAVE  CONNECT |\n";
static char D1[]      = "|   %02u     %02u      %02u      %02u    | "
                       "  %02u     %02u      %02u      %02u       |\n";
static char D2[]      = "|   %02u     %-3s     %-3s     %02u    | "
                       "  %02u     %-3s     %-3s     %02u    %02u |\n";
static char D3[]      = "|   %02u     %-3s     %-3s     %02u    | "
                       "  %02u    %-3s    %-3s   %02u   %-7s |\n";

void ShowParam( HITLIST *hlp ) { 

     FILEINFO *fp = hlp->fi;
     USHORT ii;
     BNKTIMBRE *bt = (BNKTIMBRE *)fp->ibuf;
     short (*getfunc)( FILEINFO *bnk, BYTE *buf );
     char vocmsg[80];
     
     switch( fp->ftype ) {
     case INSFILE:
          getfunc = GetINSInst;
          break;
     case SBIFILE:
          getfunc = GetSBIInst;
          break;
     case BNKFILE:
          getfunc = GetBNKInst;
          break;
     case IBKFILE:
          getfunc = GetIBKInst;
          break;
     default:
          fprintf( stderr, "Invalid File Type: %s\n", fp->path );
          return;
          }
 
     fprintf( stdout, "SBANK Instrument List\n" );     
     fprintf( stdout, "File: %s\n", fp->path );
     
     for (ii = 0; ii < fp->nrname; ++ii) {
          if (hlp->hlst[ii]) {       
               fp->curidx = ii;
               getfunc( fp, (BYTE *)bt );
               if (bt->mode)
                    sprintf( vocmsg, "Perc: %2s Pitch: %02.2i", 
                                      PrcVoc(bt->percVoice), bt->op1.fm);
               else if (bt->percVoice != 0)
                    sprintf( vocmsg, "Melodic Offset: %+02.2i", 
                                                       bt->percVoice );
               else
                    strcpy( vocmsg, "Melodic" );
               fprintf( stdout, "\n" );
               fprintf( stdout, HorzBar );               
               fprintf( stdout, Head, ii, fp->name[ii], vocmsg );
               fprintf( stdout, HorzBar );
               fprintf( stdout, L1 );               
               fprintf( stdout, D1, 
                        bt->op1.attack, 
                        bt->op1.decay, 
                       (15 - bt->op1.sustLevel), 
                        bt->op1.release,
                        bt->op0.attack, 
                        bt->op0.decay, 
                       (15 - bt->op0.sustLevel), 
                        bt->op0.release );        
               fprintf( stdout, SpcBar );
               fprintf( stdout, L2 );               
               fprintf( stdout, D2,
                       (63 - bt->op1.output), 
                       (bt->op1.ksr ? "Yes" : "No "), 
                       (bt->op1.sustain ? "Yes" : "No "),
                        bt->op1.freqMult,
                       (63 - bt->op0.output), 
                       (bt->op0.ksr ? "Yes" : "No "), 
                       (bt->op0.sustain ? "Yes" : "No "),
                        bt->op0.freqMult,
                        bt->op0.feedBack );
               fprintf( stdout, SpcBar );
               fprintf( stdout, L3 );               
               fprintf( stdout, D3,
                        bt->op1.ksl, 
                       (bt->op1.am ? "Yes" : "No "), 
                       (bt->op1.vib ? "Yes" : "No "),
                        bt->wave1,
                        bt->op0.ksl, 
                       (bt->op0.am ? "Yes" : "No "), 
                       (bt->op0.vib ? "Yes" : "No "),
                        bt->wave0,
                       (bt->op0.fm ? "FreqMod" : "AddSyn "));             
               fprintf( stdout, HorzBar );                             
               }
          }
     return;
     }

 /* ////////////////////////////////////////////////////////////////// */ 

 static char PrcInst[6][3] = { "BD", "SD", "TT", "CY", "HH", "" };

 char *PrcVoc(short n) {
    short idx = 5; /* default to Blank */
   
    if ((n >= BASSDRUM) && (n <= HIHAT))
       idx = n-BASSDRUM;
    return PrcInst[idx];
    }


/* ////////////////////////////////////////////////////////////////// */ 

short DelFromBank( HITLIST *hl ) {
     USHORT ii;
     FILEINFO *fp = hl->fi;
     BNKHDR   *bh = (BNKHDR *)fp->fbuf;
     
     void (*delfunc)( HITLIST *hp, USHORT ii );
     
     if (!(fp->ftype & ISBANK)) {
          strcpy( fp->emsg, "Can only delete from a bank file.\n" );
          return( -1 );
          }
     if (fp->ftype & BNKFILE)
          delfunc = DelBNKInst;
     else delfunc = DelIBKInst;

     for (ii = 0; ii < fp->nrname; ++ii) { /* Note: nrname will change */
          if (hl->hlst[ii]) {
               delfunc( hl, ii );
               fprintf( stdout, "%s => %-8s  [%s]\n", fp->path, fp->curnm,
                        "Delete" );
               --ii;              /* back up - the array's renumbered */
               }
          }
     
     if (fp->ftype & BNKFILE) {          
          _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
          if (_write( fp->fh, fp->fbuf, sizeof( BNKHDR )) == -1) {
               sprintf( fp->emsg, "%s: Writing BNKHDR.\n",
                    strerror( errno ) );
               return( -1 );
               }

          _lseek( fp->fh, bh->offsetIndex, SEEK_SET ); /* move to names */
          if (_write( fp->fh, fp->infp, (sizeof( BNKENTRY ) * bh->nrEntry))
               == -1) {
               sprintf( fp->emsg, "%s: Writing BNK Names.\n",
                    strerror( errno ) );
               return( -1 );
               }
          }
     else { /* IBK file */
          _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
          if (_write( fp->fh, fp->fbuf, sizeof( IBKFMT )) == -1) {
               sprintf( fp->emsg, "%s: Writing IBK instrument file.\n",
                    strerror( errno ) );
               return( -1 );
               }
          }

     return( 0 );         
     }

/* ////////////////////////////////////////////////////////////////// */ 
     
void DelBNKInst( HITLIST *hp, USHORT idx ) {
     FILEINFO *fp = hp->fi;
     BNKHDR   *bh = (BNKHDR *)fp->fbuf;
     BNKENTRY temp;
     BNKENTRY *be = (BNKENTRY *)fp->infp;
     USHORT    ii;
     
     temp = be[idx];
     temp.usedFlag = 0;
     strcpy( fp->curnm, be[idx].TimbreName );
     
     for (ii = idx; ii < fp->nrname-1; ++ii) {
          be[ii] = be[ii+1]; /* copy up */
          hp->hlst[ii] = hp->hlst[ii+1];
          }
     be[ii] = temp;
     hp->hlst[ii] = 0;
     fp->nrname--;
     bh->nrDefined--;
     hp->hlen--;
     return;
     }

/* ////////////////////////////////////////////////////////////////// */ 
void DelIBKInst( HITLIST *hp, USHORT idx ) {
     FILEINFO *fp = hp->fi;
     IBKFMT   *ip = (IBKFMT *)fp->fbuf;
     USHORT    ii;
     
     strcpy( fp->curnm, ip->name[idx] );
     
     for (ii = idx; ii < fp->nrname-1; ++ii) {
          strcpy( ip->name[ii], ip->name[ii+1] ); /* copy up */
          ip->snd[ii] = ip->snd[ii+1]; /* copy up */
          hp->hlst[ii] = hp->hlst[ii+1];
          }
     StrFill( ip->name[ii], 0, NAMLEN-1 );
     hp->hlst[ii] = 0;
     fp->nrname--;
     hp->hlen--;
     return;
     }
