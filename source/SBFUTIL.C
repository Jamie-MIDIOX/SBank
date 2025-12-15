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
#include "sbfio.h"

/* Various Utility Routines for SBANK */
/* Created 91.01.14 by Jamie O'Connell (DBDD) */
/* Copyright (c) 1991 by Jamie O'Connell */

static void IOP2BOP( BNKOPR *bp, INSOPR *ip );
static void BOP2IOP( INSOPR *ip, BNKOPR *bp );
static void BOP2BOP( BNKOPR *bp, BNKOPR *sp );

short  MakeINS( FILEINFO *fip ) {
     INSFMT *p;
     
     fip->fbuf = calloc( 1, sizeof( INSFMT ));
     if (fip->fbuf == NULL) {
          sprintf( fip->emsg, "%s: Obtaining space for INS.\n", 
		   strerror( ENOMEM ) );
	  return( -1 );
          }
     p = (INSFMT *)fip->fbuf;       

/* That's it for INS */
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */
     
short  MakeBNK( FILEINFO *fip ) {
     BNKHDR   *p;
     BNKENTRY *bnp;
     short    ii;
     
     fip->fbuf = calloc( 1, sizeof( BNKHDR ));
     if (fip->fbuf == NULL) {
          sprintf( fip->emsg, "%s: Obtaining space for BNK header.\n", 
		   strerror( ENOMEM ) );
	  return( -1 );
          }
     p = (BNKHDR *)fip->fbuf;

/* assign non-zero fields */
     
     p->majorVersion = BNKMAJOR;
     p->minorVersion = BNKMINOR;     
     strncpy( p->sig, BNKSIG, strlen( BNKSIG ));

     p->nrEntry = BNKNRNAME; /* make room for some names */
     p->offsetIndex = (long)sizeof( BNKHDR );
     bnp = (BNKENTRY *)calloc( BNKNRNAME, sizeof( BNKENTRY ));
     if (bnp == NULL) {
          sprintf( fip->emsg, "%s: Obtaining space for BNK names.\n", 
		   strerror( ENOMEM ) );
	  return( -1 );
          }

     for (ii = 0; ii < BNKNRNAME; ++ii) 
          bnp[ii].nrReference = ii;	     

     p->offsetTimbre = p->offsetIndex + (BNKNRNAME * sizeof( BNKENTRY ));
     fip->infp = bnp;
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */
     
short  MakeSBI( FILEINFO *fip ) {
     SBIFMT *p;
     
     fip->fbuf = calloc( 1, sizeof( SBIFMT ));
     if (fip->fbuf == NULL) {
          sprintf( fip->emsg, "%s: Obtaining space for SBI.\n", 
		   strerror( ENOMEM ) );
	  return( -1 );
          }
     p = (SBIFMT *)fip->fbuf;
     strncpy( p->sig, SBISIG, strlen( SBISIG ) );

/* That's it to start */
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */
     
short  MakeIBK( FILEINFO *fip ) {
     IBKFMT *p;

     fip->fbuf = calloc( 1, sizeof( IBKFMT ));
     if (fip->fbuf == NULL) {
          sprintf( fip->emsg, "%s: Obtaining space for IBK file.\n", 
		   strerror( ENOMEM ) );
	  return( -1 );
          }
     p = (IBKFMT *)fip->fbuf;
     strncpy( p->sig, IBKSIG, strlen( IBKSIG ) );
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Retrieve an INS instrument and translate it into internal (SBI) format */

short GetINSInst( FILEINFO *fp, BYTE *buf ) {

     INS2BNK( (BNKTIMBRE *)buf, (INSFMT *)(fp->fbuf) );
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Retrieve an SBI instrument and translate it into internal (BNK) format */

short GetSBIInst( FILEINFO *fp, BYTE *buf ) {
     SBIFMT   *sp = (SBIFMT *)(fp->fbuf);

     SBI2BNK( (BNKTIMBRE *)buf, &sp->snd );     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Retrieve an IBK instrument and translate it into internal (BNK) format */

short GetIBKInst( FILEINFO *fp, BYTE *buf ) {
     SBTIMBRE *sbp;
     IBKFMT   *ip = (IBKFMT *)(fp->fbuf);
     
     sbp = &ip->snd[fp->curidx];
     SBI2BNK( (BNKTIMBRE *)buf, sbp );

     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Retrieve and translate a BNK instrument */
     
short GetBNKInst( FILEINFO *fp, BYTE *buf ) {     
     
     if (ReadBNKInst( fp, fp->curidx ) != 0 )
	  return( -1 );
     BNK2BNK( (BNKTIMBRE *)buf, (BNKTIMBRE *)fp->ubuf );
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Translate INS format into our internal (SBI) format */
/* We use the BNK internal timbre format (see BNK.H) */
     
short INS2BNK( BNKTIMBRE *bp, INSFMT *ip ) {
     memset( bp, 0x00, sizeof( BNKTIMBRE ));
     
     bp->mode = ip->mode & 0x01; /* 0 = melodic, 1 = percussive */
     bp->percVoice = bp->mode ? (ip->vnum & 0x0F) : ip->vnum;
     
     IOP2BOP( &bp->op0, &ip->mod );
     IOP2BOP( &bp->op1, &ip->car );
     
     bp->wave0 = (BYTE)ip->modwave & 0x07;
     bp->wave1 = (BYTE)ip->carwave & 0x07;
     
     return( 0 );
     }
     
/* ////////////////////////////////////////////////////////////////// */    
/* The INS format is word sized - BNK is BYTE */
     
void IOP2BOP( BNKOPR *bp, INSOPR *ip ) {
     bp->ksl       = (BYTE)ip->ksl & 0x03;
     bp->freqMult  = (BYTE)ip->freqMult & 0x0F;
     bp->feedBack  = (BYTE)ip->feedBack & 0x07;
     bp->attack    = (BYTE)ip->attack & 0x0F;
     bp->sustLevel = (BYTE)ip->sustLevel & 0x0F;
     bp->sustain   = (BYTE)ip->sustain & 0x01;
     bp->decay     = (BYTE)ip->decay & 0x0F;
     bp->release   = (BYTE)ip->release & 0x0F;
     bp->output    = (BYTE)ip->outputLevel & 0x3F;
     bp->am        = (BYTE)ip->am & 0x01;
     bp->vib       = (BYTE)ip->vib & 0x01;
     bp->ksr       = (BYTE)ip->ksr & 0x01;
     bp->fm        = (BYTE)ip->fm & 0xFF; /* used as drum pitch in op1 */
     
     return;
     }
     
/* ////////////////////////////////////////////////////////////////// */    
/* Translate BNK format into our internal (BNK) format */
/* We use the BNK internal timbre format (see BNK.H) */
/* this is provided to prevent out of range numbers from creeping in */
     
short BNK2BNK( BNKTIMBRE *bp, BNKTIMBRE *sp ) {
     memset( bp, 0x00, sizeof( BNKTIMBRE ));
     
     bp->mode = sp->mode & 0x01;
     bp->percVoice = bp->mode ? (sp->percVoice & 0x0F) : sp->percVoice;
     
     BOP2BOP( &bp->op0, &sp->op0 );
     BOP2BOP( &bp->op1, &sp->op1 );
     
     bp->wave0 = sp->wave0 & 0x07;
     bp->wave1 = sp->wave1 & 0x07;
     
     return( 0 );
     }
     
/* ////////////////////////////////////////////////////////////////// */    
/* The INS format is word sized - BNK is BYTE */
     
void BOP2BOP( BNKOPR *bp, BNKOPR *sp ) {
     bp->ksl       = sp->ksl & 0x03;
     bp->freqMult  = sp->freqMult & 0x0F;
     bp->feedBack  = sp->feedBack & 0x07;
     bp->attack    = sp->attack & 0x0F;
     bp->sustLevel = sp->sustLevel & 0x0F;
     bp->sustain   = sp->sustain & 0x01;
     bp->decay     = sp->decay & 0x0F;
     bp->release   = sp->release & 0x0F;
     bp->output    = sp->output & 0x3F;
     bp->am        = sp->am & 0x01;
     bp->vib       = sp->vib & 0x01;
     bp->ksr       = sp->ksr & 0x01;
     bp->fm        = sp->fm & 0xFF;
     
     return;
     }

/* ////////////////////////////////////////////////////////////////// */    

short  SBI2BNK( BNKTIMBRE *ip, SBTIMBRE *sp ) {
     BNKOPR *imop    = &ip->op0;
     BNKOPR *icop    = &ip->op1;
     
     memset( ip, 0x00, sizeof( BNKTIMBRE ));

     if (sp->transpos != 0) {  // this takes priority
         ip->mode       =  0x00; 
         ip->percVoice  =  sp->transpos;
         icop->fm       =  0x00;         
         }         
     else if (sp->percvoc != 0) {
         ip->mode       =  0x01; 
         ip->percVoice  =  (char)sp->percvoc & 0x0F;
         icop->fm       =  sp->dpitch;
         }

     imop->ksl       = (sp->modscal & 0xC0) >> 6;
     imop->freqMult  = (sp->modchar & 0x0F);
     imop->feedBack  = (sp->feedback & 0x0E) >> 1;
     imop->attack    = (sp->modad & 0xF0) >> 4;
     imop->sustLevel = (sp->modsr & 0xF0) >> 4;
     imop->sustain   = (sp->modchar & 0x20) >> 5;
     imop->decay     = (sp->modad & 0x0F);
     imop->release   = (sp->modsr & 0x0F);
     imop->output    = (sp->modscal & 0x3F);
     imop->am        = (sp->modchar & 0x80) >> 7;
     imop->vib       = (sp->modchar & 0x40) >> 6;
     imop->ksr       = (sp->modchar & 0x10) >> 4;
     imop->fm        = (~sp->feedback & 0x01);
     
     icop->ksl       = (sp->carscal & 0xC0) >> 6;
     icop->freqMult  = (sp->carchar & 0x0F);
     icop->feedBack  = 0;
     icop->attack    = (sp->carad & 0xF0) >> 4;
     icop->sustLevel = (sp->carsr & 0xF0) >> 4;
     icop->sustain   = (sp->carchar & 0x20) >> 5;
     icop->decay     = (sp->carad & 0x0F);
     icop->release   = (sp->carsr & 0x0F);
     icop->output    = (sp->carscal & 0x3F);
     icop->am        = (sp->carchar & 0x80) >> 7;
     icop->vib       = (sp->carchar & 0x40) >> 6;
     icop->ksr       = (sp->carchar & 0x10) >> 4;
      
     ip->wave0 = sp->modwave;
     ip->wave1 = sp->carwave;
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */      
/* Translate a BNK timbre */

short BNK2SBI( SBTIMBRE *sbp, BNKTIMBRE *bnp ) {
     BNKOPR *bmop = &bnp->op0;
     BNKOPR *bcop = &bnp->op1;
     short ii;
     
     memset( sbp, 0x00, sizeof( SBTIMBRE ));
     
     sbp->modchar  = (bmop->am & 0x01) << 7;    /* Bit 7 of modchar is AM */
     sbp->modchar |= ((bmop->vib & 0x01) << 6); /* Bit 6 is VIB */
     sbp->modchar |= ((bmop->sustain & 0x01) << 5); /* Bit 5 is Sustain snd */
     sbp->modchar |= ((bmop->ksr & 0x01) << 4); /* Bit 4: envelope scaling */
     sbp->modchar |= (bmop->freqMult & 0x0F);   /* Bits 3-0: Frequency Mult */

     sbp->modscal  = (bmop->ksl & 0x03) << 6; /* Bit 7-6: level scaling KSL */
     sbp->modscal |= (bmop->output & 0x3F);   /* Bit 5-0: output level */

     sbp->modad    = (bmop->attack & 0x0F) << 4; /* Bit 7-4: Attack Rate AR */
     sbp->modad   |= (bmop->decay & 0x0F);       /* Bit 3-0: Decay Rate DR */

     sbp->modsr    = (bmop->sustLevel & 0x0F) << 4; /* Bit 7-4: Sus Lev SL */
     sbp->modsr   |= (bmop->release & 0x0F);   /* Bit 3-0: Release Rate RR */
     sbp->modwave  = (bnp->wave0 & 0x07); /* Bit 7-2 clear - Bit 1-0 WS */ 

     sbp->carchar  = (bcop->am & 0x01) << 7;   
     sbp->carchar |= ((bcop->vib & 0x01) << 6); 
     sbp->carchar |= ((bcop->sustain & 0x01) << 5);
     sbp->carchar |= ((bcop->ksr & 0x01) << 4); 
     sbp->carchar |= (bcop->freqMult & 0x0F);   
     
     sbp->carscal  = (bcop->ksl & 0x03) << 6;
     sbp->carscal |= (bcop->output & 0x3F);
     
     sbp->carad    = (bcop->attack & 0x0F) << 4;
     sbp->carad   |= (bcop->decay & 0x0F);     
     
     sbp->carsr    = (bcop->sustLevel & 0x0F) << 4; 
     sbp->carsr   |= (bcop->release & 0x0F);       
     
     sbp->carwave = (bnp->wave1 & 0x07); /* Bit 7-2 clear - Bit 1-0 WS */
 
     sbp->feedback  = (bmop->feedBack & 0x07) << 1;
     sbp->feedback |= (~bmop->fm & 0x01);
     sbp->percvoc   = bnp->mode ? (bnp->percVoice & 0x0F) : 0;
     sbp->transpos  = bnp->mode ? 0 : bnp->percVoice;
     sbp->dpitch    = bnp->mode ? bcop->fm : 0;
     
     for (ii = 0; ii < 2; ++ii)   /* clear out unused stuff */
          sbp->rsv[ii] = 0x00;	     
  
     return( 0 );
     }
     
/* ////////////////////////////////////////////////////////////////// */
/* Translate INS format into our internal (SBI) format                */
/* We use the BNK internal timbre format (see BNK.H)                  */
     
short BNK2INS( INSFMT *ip, BNKTIMBRE *bp ) {
     memset( ip, 0x00, sizeof( INSFMT ));
     
     ip->mode = bp->mode & 0x01;
     ip->vnum = ip->mode ? (bp->percVoice & 0x0F) : bp->percVoice;
     
     BOP2IOP( &ip->mod, &bp->op0 );
     BOP2IOP( &ip->car, &bp->op1 );
     
     ip->modwave = bp->wave0;
     ip->carwave = bp->wave1;
     
     return( 0 );
     }
     
/* ////////////////////////////////////////////////////////////////// */    
/* The INS format is word sized - BNK is BYTE */
     
void BOP2IOP( INSOPR *ip, BNKOPR *bp ) {
     ip->ksl         = bp->ksl;
     ip->freqMult    = bp->freqMult;
     ip->feedBack    = bp->feedBack;
     ip->attack      = bp->attack;
     ip->sustLevel   = bp->sustLevel;
     ip->sustain     = bp->sustain;
     ip->decay       = bp->decay;
     ip->release     = bp->release;
     ip->outputLevel = bp->output;
     ip->am          = bp->am;
     ip->vib         = bp->vib;
     ip->ksr         = bp->ksr;
     ip->fm          = bp->fm;

     return;
     }

/* ////////////////////////////////////////////////////////////////// */
/* Binary Search for Name */     
     
BOOLEAN LocateBNKName( FILEINFO *fp, char *nm, USHORT *idx ) {
     short lo = 0;
     short hi = fp->nrname-1;
     short mid = 0, res = 0;
     
     if (!fp->nrname)
     { /* no names stored */
        *idx = 0;
	    return( FALSE );
     }
	  
     while (lo <= hi)
     {
	    mid = (hi+lo+1)/2; /* divide by 2 */
	    res = _stricmp( nm, fp->name[mid] );
	    if (res > 0) 
	       lo = mid+1;     /* nm > name */
        else if (res < 0)
	       hi = mid-1;     /* nm < name */
	    else
        {               /* a match */
	        *idx = mid;
	        return( TRUE );
        }
     }

     if (res > 0)
        *idx = mid+1;
     else
        *idx = mid;

     return( FALSE ); // not found
 }

/* ////////////////////////////////////////////////////////////////// */
     
BOOLEAN LocateIBKName( FILEINFO *fp, char *nm, USHORT *idx ) {
     USHORT ii;
     short firstAvail = -1;
     
     for (ii = 0; ii < fp->nrname; ++ii) { /* see if name exists */
          if (_stricmp( nm, fp->name[ii] ) == 0)
	       break;
          if (firstAvail == -1) { // not located
               if (*fp->name[ii] == NULCHR)
                    firstAvail = ii; // found a slot
               }
          }
     *idx = ii;	  
     if (ii < fp->nrname) 
        return( TRUE );
     if (firstAvail >= 0)
        *idx = firstAvail;
     return( FALSE );
     }

/* ////////////////////////////////////////////////////////////////// */
     
long GetSndOfs( FILEINFO *fp, USHORT idx ) {
     BNKHDR   *bh = (BNKHDR *)(fp->fbuf);
     BNKENTRY *be = (BNKENTRY *)(fp->infp);
     long      sndofs;
    
     sndofs = bh->offsetTimbre + (be[idx].nrReference * sizeof( BNKTIMBRE ));

     return( sndofs );
     }
