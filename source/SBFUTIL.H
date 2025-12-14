/* SBFUTIL.H - Definitions for SBANK program */

#ifndef SBFUTIL_H
#define SBFUTIL_H

#include "ibk.h"
#include "bnk.h"

#define BNKNRNAME  64          /* create or resize BNK by this */
#define IBKNRNAME 128          /* number of names/ins in IBK */

#define MAXSIG   8             /* Max hdr read for signature */
#define NAMLEN   9             /* length of instrument name */
#define IBUFSIZE 80


typedef struct  {
   HANDLE   fh;             /* file handle */
   USHORT   mode;           /* file open mode */
   BOOLEAN  create;         /* whether to create the file */
   BOOLEAN  isopen;         /* whether or not open */
   USHORT   ftype;          /* type of file */
   char     *emsg;          /* error message */
   char     *path;          /* pathname of file */
   void     *fbuf;          /* depends on file type */
   void     *infp;          /* info ptr - depends on filetype */
   char     *ubuf;          /* buffer for translating instrument def */
   char     *ibuf;          /* Holds instrument def - SBI Format */
   char     *curnm;         /* points to current instrument name */
   USHORT   curidx;         /* current index into name array */
   USHORT   nrname;         /* extent of name array */
   char     **name;         /* instrument names */
        } FILEINFO;

/* Routines */

extern short   GetBNKInst( FILEINFO *bnk, BYTE *buf );
extern short   GetIBKInst( FILEINFO *bnk, BYTE *buf );
extern short   GetINSInst( FILEINFO *bnk, BYTE *buf );
extern short   GetSBIInst( FILEINFO *bnk, BYTE *buf );
extern short   MakeINS( FILEINFO *fip );
extern short   MakeSBI( FILEINFO *fip );
extern short   MakeBNK( FILEINFO *fip );
extern short   MakeIBK( FILEINFO *fip );
extern short   INS2BNK( BNKTIMBRE *sbtp, INSFMT *insp );
extern short   SBI2BNK( BNKTIMBRE *insp, SBTIMBRE *sbtp );
extern short   BNK2BNK( BNKTIMBRE *targp, BNKTIMBRE *srcp );
extern short   BNK2SBI( SBTIMBRE *sbtp, BNKTIMBRE *insp );
extern short   BNK2INS( INSFMT *insp, BNKTIMBRE *sbtp );
extern long    GetSndOfs( FILEINFO *fp, USHORT idx );
extern BOOLEAN LocateBNKName( FILEINFO *fp, char *nm, USHORT *idx );
extern BOOLEAN LocateIBKName( FILEINFO *fp, char *nm, USHORT *idx );
#endif

