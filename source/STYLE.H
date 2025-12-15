/* Typedefs and defines which I use -> My standard C header file */
/* Jamie O'Connell 89.12.13 */

#ifndef STYLE_H
#define STYLE_H

#define _CRT_SECURE_NO_WARNINGS

#ifndef TRUE
#define FALSE      0
#define TRUE       !FALSE
#endif

#define SUCCESS    0
#define FAIL       !SUCCESS

#define NULCHR     '\0'

#ifndef __AFX_H__
typedef int            BOOL;
typedef int            HANDLE;
typedef long           LONG;
typedef unsigned char  BYTE;
typedef unsigned int   UINT;    /* note: c++ distinguishes between  */
typedef unsigned int   WORD;
typedef unsigned long  DWORD;
typedef char *         FARSTR;
typedef char *         LPSTR;
typedef char *         HPSTR;

#define FAR    __far
#define NEAR   __near
#define PASCAL __pascal
#endif

typedef BYTE *         LPBYTE;
typedef int            BOOLEAN;
typedef unsigned       UNS;
typedef unsigned long  ULONG;
typedef unsigned short USHORT;  /*       short and int              */

#define CPNOTICE  " Copyright (c) 1991-2025 by Jamie O'Connell"
#define CPNOTECUR " Copyright (c) 2025 by Jamie O'Connell"

/* The standard file handles */

#ifdef __TURBOC__
#define  __asm  asm
#include <alloc.h>
#define halloc( a, b ) ((void huge *)(farcalloc( (unsigned long)(a), \
                                      (unsigned long)(b) )))
#define hfree           farfree
#else            /* MicroSoft */
#include <malloc.h>
#define  ENOFILE  ENOENT
#define  ENOPATH  EINVAL
#define  ENMFILE  EINVAL
#define  stpcpy(a, b) strcpy((a), (b))+strlen((a))
#endif

#define STDIN     0
#define STDOUT    1
#define STDERR    2

#endif // STYLE.H
