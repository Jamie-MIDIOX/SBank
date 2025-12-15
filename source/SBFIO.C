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
#include "sutil.h"
#include "bnk.h"
#include "ibk.h"
#include "sbank.h"
#include "sbfutil.h"
#include "sbutil.h"
#include "sbfio.h"

/* Various IO routines for SBANK */
/* Created 91.01.26 by Jamie O'Connell */
/* Copyright (c) 1991 by Jamie O'Connell */

static USHORT NameCount( char *buf, USHORT amt );

short InitFile( FILEINFO *fip ) {
     short ret = 0;
     short type;
     
/* See if file exists */

     if (_access( fip->path, 0 ) != 0) { /* doesn't exist */     
          if (fip->mode & O_CREAT)      /* but it's ok to create */
               fip->create = TRUE;
          else {
               sprintf( fip->emsg, "%s: %s\n", strerror( errno ), fip->path );
               return( -1 );
               }
          }

/* Attempt to open/create the file */

     fip->fh = _open( fip->path, fip->mode, (S_IREAD | S_IWRITE) );
     if (fip->fh == -1) {
          sprintf( fip->emsg, "%s: %s\n", strerror( errno ), fip->path ); 
          return( -1 );
          }
     fip->isopen = TRUE;
  
     if (fip->create)  /* create the file or header */
          type = DetFtype( fip );
     else type = GetFtype( fip ); 
  
     switch( type ) {
     case BNKFILE:
          if (fip->create)
               ret = MakeBNK( fip );
          else ret = ReadFile( fip, sizeof( BNKHDR ));
          break;
     case IBKFILE:
          if (fip->create)           
               ret = MakeIBK( fip );
          else ret = ReadFile( fip, sizeof( IBKFMT ));
          break;
     case INSFILE:
          if (fip->create)           
               ret = MakeINS( fip );
          else ret = ReadFile( fip, sizeof( INSFMT ));
          break;
     case SBIFILE:
          if (fip->create)           
               ret = MakeSBI( fip );
          else ret = ReadFile( fip, sizeof( SBIFMT ));
          break;
     case LISTFILE: // Ascii List of instruments
          ret = ReadFile( fip, (USHORT)_filelength( fip->fh ));
          break;
     default:
          return( -1 );
          }
          
     return( ret );
     }

/* ////////////////////////////////////////////////////////////////// */
/* Determine filetype from file name */
     
USHORT DetFtype( FILEINFO *fip ) {     
     char *ext;
     
     ext = strrchr( fip->path, '.' );

     if (ext == NULL)  /* no extension */
          fip->ftype = UNKNOWN;
     else {
          ++ext;       /* examine str after '.' */   
          if (strcmp( ext, INSEXT ) == 0)
               fip->ftype = INSFILE;              
          else if (strcmp( ext, SBIEXT ) == 0)
               fip->ftype = SBIFILE;              
          else if (strcmp( ext, BNKEXT ) == 0)
               fip->ftype = BNKFILE;              
          else if (strcmp( ext, IBKEXT ) == 0)
               fip->ftype = IBKFILE;
          else fip->ftype = UNKNOWN;
          }
     
     if (fip->ftype == UNKNOWN) 
          sprintf( fip->emsg, "Can not determine file type: %s\n", 
                   fip->path );

     return( fip->ftype );
     }

/* ////////////////////////////////////////////////////////////////// */ 
/* Determine filetype from file header */
     
USHORT GetFtype( FILEINFO *fip ) {     
     char idbuf[MAXSIG];
     void *ip = idbuf;
     char *ext;
     
     if (fip->ftype == LISTFILE) // already set
          return( fip->ftype );

     _lseek( fip->fh, 0L, SEEK_SET ); /* rewind */
     _read( fip->fh, ip, MAXSIG );

     if (strncmp( BNKSIG, ((BNKHDR *)ip)->sig, strlen( BNKSIG )) == 0)
          fip->ftype = BNKFILE;
     else if (strncmp( BNKSIGMV, ((BNKHDR *)ip)->sig, strlen( BNKSIG )) == 0)
          fip->ftype = BNKFILE;  /* Media Vision header */
     else if (strncmp( IBKSIG, ((IBKFMT *)ip)->sig, strlen( IBKSIG )) == 0)
          fip->ftype = IBKFILE;           
     else if (strncmp( SBISIG, ((SBIFMT *)ip)->sig, strlen( SBISIG )) == 0)
          fip->ftype = SBIFILE;
     else {
          ext = strrchr( fip->path, '.' );
          if (ext == NULL)  /* no extension */
               fip->ftype = UNKNOWN;
          else if (strcmp( ++ext, INSEXT ) == 0)
               fip->ftype = INSFILE;              
          else fip->ftype = UNKNOWN;
          }
     
     if (fip->ftype == UNKNOWN) 
          sprintf( fip->emsg, "Can not determine file type: %s\n", 
                   fip->path );

     return( fip->ftype );
     }
/* ////////////////////////////////////////////////////////////////// */

/* retrieve names and assign array of pointers */
     
short GetNames( FILEINFO *fip ) {     
     IBKFMT   *ip;
     BNKHDR   *bp;
     BNKENTRY *bnp;
     char     *np;
     USHORT    ii;
     
     if (fip->ftype == BNKFILE) {
          bp = (BNKHDR *)fip->fbuf;
          if (!fip->create) {
               bnp = (BNKENTRY *)calloc( bp->nrEntry, sizeof( BNKENTRY ));
               if (bnp == NULL) {
                    sprintf( fip->emsg, 
                             "%s: Obtaining space for BNK names.\n", 
                             strerror( ENOMEM ));
                     return( -1 );
                    }
               fip->infp = bnp;        
               _lseek( fip->fh, bp->offsetIndex, SEEK_SET );
               if (_read( fip->fh, bnp, bp->nrEntry * sizeof( BNKENTRY ))
                         == -1) {
                    sprintf( fip->emsg, "%s: Reading BNK names.\n", 
                             strerror( ENOMEM ));
                    return( -1 );
                    }
               }
          else bnp = (BNKENTRY *)fip->infp; /* memory's already alloc'd */
          fip->name = (char **)calloc( bp->nrEntry, sizeof( char * ));
          if (fip->name == NULL) {
               sprintf( fip->emsg, "%s: Obtaining space for name array.\n", 
                        strerror( ENOMEM ));
               return( -1 );
               }
          fip->nrname = bp->nrDefined;
          for (ii = 0; ii < bp->nrEntry; ++ii)  /* point to all slots */
               fip->name[ii] = bnp[ii].TimbreName;
          }
     else if (fip->ftype == IBKFILE) {
          ip = (IBKFMT *)fip->fbuf;
          fip->name = (char **)calloc( IBKNRNAME, sizeof( char * ));
          if (fip->name == NULL) {
               sprintf( fip->emsg, "%s: Obtaining space for name array.\n", 
                        strerror( ENOMEM ));
               return( -1 );
               }
          fip->nrname = IBKNRNAME; /* use whole Bank */
          for (ii = 0; ii < IBKNRNAME; ++ii)  /* point to all slots */
               fip->name[ii] = ip->name[ii];
          }
     else if (fip->ftype == LISTFILE) { // Ascii list of names
          np = (char *)fip->fbuf;
          fip->nrname = NameCount( fip->fbuf, (USHORT)_filelength( fip->fh ));
          fip->name = (char **)calloc( fip->nrname, sizeof( char * ));
          if (fip->name == NULL) {
               sprintf( fip->emsg, "%s: Obtaining space for name array.\n", 
                        strerror( ENOMEM ));
               return( -1 );
               }
          for (ii = 0; ii < fip->nrname; ++ii) { /* point to all slots */
               fip->name[ii] = np;
               np = np + strlen( np )+1;
               while (*np == NULCHR)
                    ++np;
               }
          }
     else {  /* not a bank file - just assign filename */
          fip->nrname = 1;
          fip->name = (char **)calloc( 1, sizeof( char * ));
          if (fip->name == NULL) {
               sprintf( fip->emsg, "%s: Obtaining space for name ptr.\n", 
                        strerror( ENOMEM ));
               return( -1 );
               }
          fip->name[0] = MakeName( fip->path, fip->curnm );
          }
          
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */ 
/* Count the ASCII names in a file, while canonizing them */

USHORT NameCount( char *buf, USHORT amt ) {
     USHORT ct = 0;
     USHORT ii;
     BOOLEAN inname = FALSE;
     char *p = buf;
     
     for (ii = 0; ii < amt; ++p, ++ii) {
          switch (*p) {
             case '\n':
             case '\t':
             case '\r':
             case '\0':
             case ' ':
                if (inname) 
                    inname = FALSE;            
                *p = '\0';
                break;
             case '\x1A': // ^Z (Eof)
                inname = FALSE;            
                goto EndFile;
             default:
                if (!inname) {
                    ++ct; // found a name
                    inname = TRUE; // switch state
                    }
                break;
                }
          }
     
EndFile:
     return( ct );
     }  

/* ////////////////////////////////////////////////////////////////// */ 
/* Read either the whole file or just the header depending on type */
     
short  ReadFile( FILEINFO *fip, USHORT amount ) {
     
     fip->fbuf = calloc( 1, amount );
     if (fip->fbuf == NULL) {
          sprintf( fip->emsg, "%s: Obtaining File.\n", 
                   strerror( ENOMEM ) );
          return( -1 );
          }
       
     _lseek( fip->fh, 0L, SEEK_SET ); /* rewind */
     if (_read( fip->fh, fip->fbuf, amount ) == -1) {
          sprintf( fip->emsg, "%s: Obtaining File.\n",
                   strerror( errno ) );
          return( -1 );
          }
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Read an instrument from a BNK file */
     
short  ReadBNKInst( FILEINFO *fip, USHORT idx ) {
     BNKENTRY *bnp;
     BNKHDR   *bh = (BNKHDR *)(fip->fbuf);
     USHORT    dref;
     long      defofs;
     
     bnp = (BNKENTRY *)(fip->infp);
     bnp += idx;                 /* move to desired entry */
     dref = bnp->nrReference;
     defofs = bh->offsetTimbre + (dref * sizeof( BNKTIMBRE ));

     _lseek( fip->fh, defofs, SEEK_SET ); /* position */
     if (_read( fip->fh, fip->ubuf, sizeof( BNKTIMBRE )) == -1) {
          sprintf( fip->emsg, "%s: Obtaining BNK instrument data.\n",
                   strerror( errno ) );
          return( -1 );
          }
     return( 0 );
     }
     
/* ////////////////////////////////////////////////////////////////// */    
/* Translate and Write an INS instrument */

short PutINSInst( FILEINFO *fp, BYTE *buf ) {
     
     BNK2INS( (INSFMT *)(fp->fbuf), (BNKTIMBRE *)buf );

     _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
     if (_write( fp->fh, fp->fbuf, sizeof( INSFMT )) == -1) {
          sprintf( fp->emsg, "%s: Writing INS instrument file.\n",
                   strerror( errno ) );
          return( -1 );
          }
     sprintf( fp->emsg, "%-8s => %s\n", fp->curnm, fp->path );
     
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Translate and Write an SBI instrument */

short PutSBIInst( FILEINFO *fp, BYTE *buf ) {
     SBIFMT *sb = (SBIFMT *)(fp->fbuf);
     
     BNK2SBI( &sb->snd, (BNKTIMBRE *)buf );
     strcpy( sb->name, fp->curnm );

     _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
     if (_write( fp->fh, sb, sizeof( SBIFMT )) == -1) {
          sprintf( fp->emsg, "%s: Writing SBI instrument file.\n",
                   strerror( errno ) );
          return( -1 );
          }
     sprintf( fp->emsg, "%-8s => %s\n", fp->curnm, fp->path );
          
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Translate and Write an IBK instrument */

short PutIBKInst( FILEINFO *fp, BYTE *buf, USHORT oprs )
{
     IBKFMT   *ib = (IBKFMT *)(fp->fbuf);
     SBTIMBRE *sb;
     USHORT   ii;
     BOOLEAN  exists;
     
     exists = LocateIBKName( fp, fp->curnm, &ii );
     fp->curidx = ii;         /* regardless */

     if (exists) {   /* name found */
          if (!(oprs & UPDATE)) {
               sprintf( fp->emsg, "%-8s     [Instrument exists]\n", 
                        fp->curnm );
               return( -1 );
               }
          }
     else {                   /* name not found */
          if (!(oprs & APPEND)) {
               sprintf( fp->emsg, "%-8s     [Instrument not found]\n", 
                        fp->curnm );
               return( -1 );
               }
          if (fp->curidx >= IBKNRNAME) {
               sprintf( fp->emsg, "Bank is full: %s\n", fp->path );
               return( 1 );    /* return non-zero so msg gets displayed */
               }
          strcpy( StrFill( ib->name[fp->curidx], 0, NAMLEN-1 ), fp->curnm );
          }

     sb = &ib->snd[fp->curidx];
     BNK2SBI( sb, (BNKTIMBRE *)buf );

/* write the whole file (for now) */
     
     _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
     if (_write( fp->fh, ib, sizeof( IBKFMT )) == -1) {
          sprintf( fp->emsg, "%s: Writing IBK instrument file.\n",
                   strerror( errno ) );
          return( -1 );
          }
     sprintf( fp->emsg, "%-8s => %s  [%s]\n", fp->curnm, fp->path,
          (exists ? "Update" : "Append") );
          
     return( 0 );
     }

/* ////////////////////////////////////////////////////////////////// */    
/* Translate and Write a BNK instrument */
     
short PutBNKInst( FILEINFO *fp, BYTE *buf, USHORT oprs )
{     
     BOOLEAN exists;
     USHORT  ii;

     exists = LocateBNKName( fp, fp->curnm, &ii );
     fp->curidx = ii;

     if (exists) {           /* name found */
          if (!(oprs & UPDATE)) {
               sprintf( fp->emsg, "%-8s     [Instrument exists]\n", 
                        fp->curnm );
               return( -1 );
               }
          }
     else {                   /* name not found */
          if (!(oprs & APPEND)) {
               sprintf( fp->emsg, "%-8s     [Instrument not found]\n",
                        fp->curnm );
               return( -1 );
               }
          if (InsertBNKName( fp, fp->curnm, ii ) != 0) /* fill in names */
               return( -1 );              
          }

/* translate to BNKTIMBRE */
          
     BNK2BNK( (BNKTIMBRE *)(fp->ubuf), (BNKTIMBRE *)buf );
     if (WriteBNKSnd( fp, (BNKTIMBRE *)(fp->ubuf), ii ))
          return( -1 );
     sprintf( fp->emsg, "%-8s => %s  [%s]\n", fp->curnm, fp->path,
          (exists ? "Update" : "Append") );
  
     return( 0 );
 }
     
/* ////////////////////////////////////////////////////////////////// */    
     
short WriteBNKSnd( FILEINFO *fp, BNKTIMBRE *bp, USHORT idx )
{
     long sndofs;

     sndofs = GetSndOfs( fp, idx );

     _lseek( fp->fh, sndofs, SEEK_SET ); /* rewind */
     if (_write( fp->fh, bp, sizeof( BNKTIMBRE )) == -1) {
          sprintf( fp->emsg, "%s: Writing BNK instrument file.\n",
                   strerror( errno ) );
          return( -1 );
          }
     return( 0 );
}       

/* ////////////////////////////////////////////////////////////////// */

short InsertBNKName( FILEINFO *fp, char *nm, USHORT idx )
{
     BNKHDR   *bh = (BNKHDR *)(fp->fbuf);
     BNKENTRY *be = (BNKENTRY *)(fp->infp);
     BNKENTRY temp;
     USHORT ii;
    
     if (bh->nrDefined >= bh->nrEntry) {
          if (ExpandBNK( fp ) != 0)
               return( -1 );
          be = (BNKENTRY *)(fp->infp);   /* reset - this may have changed */
          }
     temp = be[bh->nrDefined];
     
     for (ii = bh->nrDefined; ii > idx; --ii) 
          be[ii] = be[ii-1];  /* copy up */
     be[idx] = temp;

     strcpy( be[idx].TimbreName, nm );
     be[idx].usedFlag = 1;

     fp->nrname++;
     bh->nrDefined++;
     
     _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
     if (_write( fp->fh, fp->fbuf, sizeof( BNKHDR )) == -1) {
          sprintf( fp->emsg, "%s: Writing BNKHDR.\n",
                   strerror( errno ) );
          return( -1 );
          }

     _lseek( fp->fh, bh->offsetIndex, SEEK_SET ); /* move to names */
     if (_write( fp->fh, be, (sizeof( BNKENTRY ) * bh->nrEntry)) == -1) {
          sprintf( fp->emsg, "%s: Writing BNK Names.\n",
                   strerror( errno ) );
          return( -1 );
          }
     return( 0 );
}

/* ////////////////////////////////////////////////////////////////// */
     
short ExpandBNK( FILEINFO *fp )
{
	 BNKHDR    *bh = (BNKHDR *)(fp->fbuf);
	 USHORT 	nrname = bh->nrEntry + BNKNRNAME;
	 char	  **nmp;
     BNKENTRY  *be;
     BNKTIMBRE *bt;
	 USHORT 	ii;
     
     if ((be = (BNKENTRY *)realloc( fp->infp, nrname * sizeof( BNKENTRY )))
             == NULL) {
          sprintf( fp->emsg, "%s:  Resizing BNKENTRY array.\n",
                   strerror( errno ) );
          return( -1 );
          }
     
     if ((nmp = (char **)realloc( fp->name, nrname * sizeof( char * )))
              == NULL) {
          sprintf( fp->emsg, "%s:  Resizing Name array.\n",
                   strerror( errno ) );
          return( -1 );
          }
     fp->name = nmp;
     if (fp->infp != (void *)be) { /* reset and recopy name ptrs */
          fp->infp = (void *)be;
          for (ii = 0; ii < bh->nrEntry; ++ii)  /* point to all slots */
               nmp[ii] = be[ii].TimbreName;
          }

     for (ii = bh->nrEntry; ii < nrname; ++ii) { /* initialize new items */
          be[ii].nrReference = ii;
          be[ii].usedFlag = 0;
          nmp[ii] = be[ii].TimbreName;
          StrFill( nmp[ii], 0, NAMLEN-1 );
          }
             
/* Now retrieve all the timbres - they will be overwritten by new array */

     if ((bt = (BNKTIMBRE *)calloc( nrname, sizeof( BNKTIMBRE ))) == NULL) {
          sprintf( fp->emsg, "%s:  Allocating BNKTIMBRE array.\n",
                   strerror( ENOMEM ) );
          return( -1 );
          }
     _lseek( fp->fh, bh->offsetTimbre, SEEK_SET ); /* position */
     if (_read( fp->fh, bt, sizeof( BNKTIMBRE ) * bh->nrEntry) == -1) {
          sprintf( fp->emsg, "%s: Obtaining BNK instrument data.\n",
                   strerror( errno ) );
          return( -1 );
          }

/* Write out the new name array */

     _lseek( fp->fh, bh->offsetIndex, SEEK_SET ); /* rewind */
     if (_write( fp->fh, be, (sizeof( BNKENTRY ) * nrname)) == -1) {
          sprintf( fp->emsg, "%s: Writing BNK Names.\n",
                   strerror( errno ) );
          return( -1 );
          }

     bh->nrEntry = nrname;
     bh->offsetTimbre = _tell( fp->fh ); 
     
/* now write the timbres back */
     
     if (_write( fp->fh, bt, (sizeof( BNKTIMBRE ) * nrname)) == -1) {
          sprintf( fp->emsg, "%s: Writing BNK Timbres.\n",
                   strerror( errno ) );
          return( -1 );
          }
     free( bt );  /* release temp space */
          
/* finally update the header */
          
     _lseek( fp->fh, 0L, SEEK_SET ); /* rewind */
     if (_write( fp->fh, bh, sizeof( BNKHDR )) == -1) {
          sprintf( fp->emsg, "%s: Writing BNKHDR.\n",
                   strerror( errno ) );
          return( -1 );
          }
          
     return( 0 );         
}
     
/* ////////////////////////////////////////////////////////////////// */

void Cleanup( FILEINFO *fip )
{

     if (fip->isopen) {
          _close( fip->fh );
          fip->isopen = FALSE;
          }
     return;
}

