#ifndef SUTIL_H
#define SUTIL_H


#ifdef __cplusplus
extern "C" {
#endif

extern char   *LTrim( char *str );
extern char   *RTrim( char *str );
extern char   *StrCatM( char *targ, char *src, ... );

#ifdef __cplusplus
}
#endif

#endif
