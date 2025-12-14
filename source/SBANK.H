/* SBANK.H - Definitions for SBANK program */

#ifndef SBANK_H
#define SBANK_H

#define MAXSRC 64
#define ERROR  -1

/* operations */

#define APPEND 0x0001
#define UPDATE 0x0002
#define MOVE   0x0004
#define DEL    0x0008
#define XTRACT 0x0010
#define TRANS  0x0020
#define LIST   0x0040
#define VIEW   0x0080
#define SHOW   0x0100
#define INCL   0x0200
#define FIND   0x0400

#endif
