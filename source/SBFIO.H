/* SBFIO.H - Definitions for SBANK program */

#ifndef SBFIO_H
#define SBFIO_H

/* FILE TYPES */

#define UNKNOWN  0x00
#define INSFILE  0x01
#define SBIFILE  0x02
#define BNKFILE  0x04
#define IBKFILE  0x08
#define LISTFILE 0x10
#define ISBANK   0x0C

extern USHORT  DetFtype( FILEINFO *fip );
extern USHORT  GetFtype( FILEINFO *fip );
extern short   GetNames( FILEINFO *fip );
extern short   ReadFile( FILEINFO *fip, USHORT amount );
extern short   ReadBNKInst( FILEINFO *fip, USHORT idx );
extern short   WriteBNKSnd( FILEINFO *fp, BNKTIMBRE *bp, USHORT idx );
extern short   InsertBNKName( FILEINFO *fp, char *nm, USHORT idx );
extern short   ExpandBNK( FILEINFO *fp );
extern short   PutINSInst( FILEINFO *bnk, BYTE *buf );
extern short   PutSBIInst( FILEINFO *bnk, BYTE *buf );
extern short   PutBNKInst( FILEINFO *bnk, BYTE *buf, USHORT oprs );
extern short   PutIBKInst( FILEINFO *bnk, BYTE *buf, USHORT oprs );
extern short   InitFile( FILEINFO *fip );
extern void    Cleanup( FILEINFO *fip );
extern void   *MakeMultiList( FILEINFO *fip, short select );

#endif
