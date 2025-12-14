/* ***************** BEGIN include file path.h *********************** */

/* path name constants (for "c") - jwo on 87.03.11 */

#define  BSLASH '\\'        /* one backslash */
#define  COLON  ':'
#define  DOT    '.'
#define  NULCHR '\0'


#if defined(__TURBOC__)              /* Borland */

#include <dir.h>
#define  MAX_PATH   MAXPATH
#define  MAX_EXT    MAXEXT
#define  FULNAME    MAXFILE+MAXEXT-1

typedef struct ffblk BRANCH;
#define attrib ff_attrib
#define name   ff_name
#define _dos_findfirst( dp, attr, infp )     findfirst( dp, infp, attr )
#define _dos_findnext( infp )                findnext( infp )

#else                                /* Microsoft */

#include <direct.h>
#define  MAX_PATH   _MAX_PATH
#define  MAX_EXT    _MAX_EXT
#define  FULNAME    _MAX_FNAME+_MAX_EXT-1
typedef  struct find_t BRANCH;

#endif

#define  NORMALF    0x0000
#define  RDONLYF    0x0001
#define  HIDDENF    0x0002
#define  SYSTEMF    0x0004
#define  VOLIDF     0x0008
#define  SUBDIRF    0x0010
#define  ARCHIVF    0x0020

#define  ANYFILE    0x0017

/* ***************** END include file path.h   *********************** */
