/* BNK.H - Definitions for ADLIB Bank File */
/* Jamie O'Connell - 91.01.13 */

#ifndef BNK_H
#define BNK_H

#define BNKEXT   "BNK"
#define INSEXT   "INS"

#define BNKSIG   "ADLIB-"
#define BNKSIGMV "MVFMS-"              /* Indentical BNK format => found */
                                       /* in Windows Driver.  JWO 920615 */
#define BNKMAJOR  0x01                 /* this is what we understand */
#define BNKMINOR  0x00

/* INS Instrument file /////////////////////////////////////////////  */

typedef struct  {                      /* 26 Bytes */
        USHORT  ksl;                   /* 00-03 */
        USHORT  freqMult;              /* 00-0E frequency multiplier */
        USHORT  feedBack;              /* 00-07 used by operator 0 only */
        USHORT  attack;                /* 00-0F */
        USHORT  sustLevel;             /* 0F-00 *** attenuation level */
        BOOLEAN sustain;               /* 01 - TRUE=sustaining sound */
        USHORT  decay;                 /* 00-0F */
        USHORT  release;               /* 00-0F */
        USHORT  outputLevel;           /* 3F-00 *** attenuation level */ 
        BOOLEAN am;                    /* 01 - TRUE=Amplitude Modulation */
        BOOLEAN vib;                   /* 01 - TRUE=Pitch Modulation */
        USHORT  ksr;                   /* 01 - TRUE */
        BOOLEAN fm;                    /* 01-00 used by operator 0 only */
        } INSOPR;                      /* FM - 01 Modulation: 00 additive */
	
typedef struct {
        char    mode;               /* 0=melodic, 1=percussive */
        char    vnum;               /* voice number (6-10), or transpose */
	INSOPR  mod;                /* modulator parms */
	INSOPR  car;                /* carrier parms */
        USHORT  modwave;            /* wave select */
	USHORT  carwave;
        char    rsv[20];            /* name? */
	USHORT  unk;
        } INSFMT;

/* BNK File ///////////////////////////////////////////////////////// */
/* Instrument bank file header */

typedef struct {
       char      majorVersion;
       char      minorVersion;
       char      sig[6];             /* signature: "ADLIB-" */
       USHORT    nrDefined;          /* number of list entries used */
       USHORT    nrEntry;            /* number of total entries in list */
       long      offsetIndex;        /* offset of start of name list */
       long      offsetTimbre;       /* offset in file of start of data */
       char      filler[8];          /* must be zero */
       } BNKHDR;


/* Name of instrument with a pointer to its position in the file */

typedef struct {
        USHORT   nrReference;       /* index into data section */
        BYTE     usedFlag;          /* 0 if this entry is not used */
        char     TimbreName[9];     /* max 8 char's + NULL */
        } BNKENTRY;


/* Operator structure for BNK Timbre */

typedef struct {                     /* 13 Bytes */
        BYTE  ksl;
        BYTE  freqMult;
        BYTE  feedBack;              /* used by operator 0 only */
        BYTE  attack;
        BYTE  sustLevel;
        BYTE  sustain;
        BYTE  decay;
        BYTE  release;
        BYTE  output;
        BYTE  am;
        BYTE  vib;
        BYTE  ksr;
        BYTE  fm;                    /* used by operator 0 only      */
        } BNKOPR;                    /* for op1 -- this is percPitch */

typedef struct {                    /* 30 Bytes */
	BYTE      mode;             /* 1 = percussion, 0 = melodic */ 
	char      percVoice;        /* percussion voice or transpose */
	BNKOPR    op0;
	BNKOPR    op1;
	BYTE      wave0;            /* wave form for operator 0 */
	BYTE      wave1;            /* wave form for operator 1 */
        } BNKTIMBRE;

/* percussive voice numbers: */

#define BASSDRUM		6
#define SNAREDRUM		7
#define TOMTOM			8
#define CYMBAL			9
#define HIHAT	               10

#endif
 