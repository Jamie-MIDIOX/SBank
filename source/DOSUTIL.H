#ifndef DOSUTIL_H
#define DOSUTIL_H


#ifdef __cplusplus
extern "C" {
#endif

extern char   *CatPath( char *dirp, char *filep );
extern char   *BuildPath( char *path, char *drvdir, char *fname, char *ext );
extern char   *ExpandPath( char *path, char *dirp, char *filep );
extern char   *AbsPath( char *abspathp, char *relpathp );
extern void   *FindFirst_( char *dirp, UNS  *attr, char *fname );
extern BOOLEAN FindNext_( void *buffp, UNS  *attr, char *fname );
extern BOOLEAN SetFAttr( char *path, UNS attr );
extern BOOLEAN ChangeDir( char *path );
extern BOOLEAN GetCurDir_( char drive, char *fpath );
extern BOOLEAN DelFile( char drive );

#ifdef __cplusplus
}
#endif

#endif
