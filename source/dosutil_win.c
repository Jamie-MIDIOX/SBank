/* 
This file was mostly created by Copilot. It is based on the legacy version, DOSUTIL.C
*/

#include "style.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <direct.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include <errno.h>
#include "path.h"
#include "dosutil.h"

/* Windows/CRT implementation of DOS utilities used by SBANK.
   Keeps the same API so higher-level code does not require changes. */

typedef struct 
{
    intptr_t handle;
    struct _finddata_t data;
} WINBRANCH;

/* The routine mallocs and returns a pointer that encapsulates the
   CRT find handle and data. Returns NULL on error. */
void *FindFirst_( char *dirp, UNS *attr, char *fname ) 
{
    WINBRANCH *branchp;

    if (!dirp || !attr || !fname)
        return NULL;

    branchp = (WINBRANCH *)malloc(sizeof(WINBRANCH));
    if (branchp == NULL)
        return NULL;

    branchp->handle = _findfirst(dirp, &branchp->data);
    if (branchp->handle == -1) {
        free(branchp);
        return NULL;
    }

    *attr = (UNS)branchp->data.attrib;
    strcpy(fname, branchp->data.name);
    return (void *)branchp;
}

/* Get next entry. Frees the branch pointer when no more entries. */
BOOLEAN FindNext_( void *buffp, UNS *attr, char *fname ) 
{
    WINBRANCH *branchp;

    if (!buffp || !attr || !fname)
        return FALSE;

    branchp = (WINBRANCH *)buffp;

    if (_findnext(branchp->handle, &branchp->data) != 0) 
    {
        _findclose(branchp->handle);
        free(branchp);
        return FALSE;
    }

    *attr = (UNS)branchp->data.attrib;
    strcpy(fname, branchp->data.name);
    return TRUE;
}

/* ChangeDir - uses CRT chdir */
BOOLEAN ChangeDir( char *path ) 
{
    if (path == NULL)
        return FALSE;
    if (_chdir(path) != 0)
        return FALSE;
    return TRUE;
}

/* GetCwd_ - Gets current directory into provided buffer */
char *GetCwd_( char *path ) 
{
    if (path == NULL)
        return NULL;
    return _getcwd(path, MAX_PATH);
}

/* GetDiskNum - A=0, B=1 ... (uses CRT _getdrive) */
short GetDiskNum( void ) 
{
    return (short)(_getdrive() - 1);
}

/* SetDiskNum - set drive (A=0, B=1 ...) */
void SetDiskNum( short drv ) 
{
    _chdrive( drv + 1 );
}

/* SetFAttr - basic mapping for read-only flag; other attributes
   are best handled via SetFileAttributes on Win32 if needed. */
BOOLEAN SetFAttr( char *path, UNS attr ) 
{
    if (path == NULL)
        return FALSE;

    /* Support read-only flag; other DOS attributes may be ignored or
       mapped in a later iteration if the project needs them. */
    if (attr & RDONLYF) {
        if (_chmod(path, _S_IREAD) != 0)
            return FALSE;
    } else {
        /* allow write */
        if (_chmod(path, _S_IREAD | _S_IWRITE) != 0)
            return FALSE;
    }
    return TRUE;
}

/* GetCurDir_ - builds "C:\full\path" for a given drive letter */
BOOLEAN GetCurDir_( char drive, char *fpath ) 
{
    char dirbuf[MAX_PATH];
    int drvnum;

    if (!fpath)
        return FALSE;

    drvnum = toupper(drive) - 'A' + 1;
    if (drvnum < 1)
        return FALSE;

    if (_getdcwd(drvnum, dirbuf, MAX_PATH) == NULL)
        return FALSE;

    /* _getdcwd returns path with or without drive letter; ensure full form */
    if (dirbuf[1] == ':' ) /* already has drive */
        snprintf(fpath, MAX_PATH, "%s", dirbuf);
    else
        snprintf(fpath, MAX_PATH, "%c:\\%s", toupper(drive), dirbuf);

    return TRUE;
}

/* DelFile - delete all files matching wildcard on a drive or path.
   If caller passed a drive letter (e.g. 'C'), implement a safe deletion
   routine. Original DOS FCB behavior is deprecated; provide a conservative
   implementation removing files that match "*.*" in current directory. */
BOOLEAN DelFile( char drive ) 
{
    char pattern[MAX_PATH];
    char namebuf[MAX_PATH];
    intptr_t handle;
    struct _finddata_t data;

    if (drive < 'A' || drive > 'Z')
        return FALSE;

    /* Build pattern "C:\\*.*" relative to root of drive */
    snprintf(pattern, MAX_PATH, "%c:\\*.*", toupper(drive));

    handle = _findfirst(pattern, &data);
    if (handle == -1)
        return FALSE;

    /* iterate and remove files (skip directories) */
    do {
        if ((data.attrib & _A_SUBDIR) == 0) {
            snprintf(namebuf, MAX_PATH, "%s\\%s", pattern, data.name); 
            /* pattern contains drive and trailing wildcard; rebuild path */
            /* better to construct full path explicitly */
            snprintf(namebuf, MAX_PATH, "%c:\\%s", toupper(drive), data.name);
            remove(namebuf);
        }
    } while (_findnext(handle, &data) == 0);

    _findclose(handle);
    return TRUE;
}

/* FileExist - uses stat */
BOOLEAN FileExist( char *path ) 
{
    struct stat buff;
    if (path == NULL)
        return FALSE;
    return (stat(path, &buff) == 0) ? TRUE : FALSE;
}
