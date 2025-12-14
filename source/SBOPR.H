#ifndef SBOPR_H
#define SBOPR_H

extern short    InitFile( FILEINFO *fip );
extern short    GetNames( FILEINFO *fip );
extern short    TransBank( FILEINFO *targ, FILEINFO *src, USHORT oprs,
                           FILEINFO *lsfile );
extern short    TransFile( FILEINFO *targ, FILEINFO *src );
extern short    DoBankUpd( FILEINFO *targ, FILEINFO *src, USHORT oprs );
extern short    DoExtract( FILEINFO *targ, FILEINFO *src, USHORT oprs );
extern short    DelFromBank( HITLIST *hlp );
extern void     ShowParam( HITLIST *hlp );
extern void     ListBank( HITLIST *hlp );
extern void     ViewBank( HITLIST *hlp );

#endif
