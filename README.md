
 SBANK is a utility to manage SoundBlaster and Adlib instrument files and
 sound banks.  It will translate between .INS, .SBI, .BNK, and .IBK files.
 In addition, it will report instrument names stored in bank files.


     Usage: SBANK BankFile [-AUMDLVSXTQ$?] [BankFile|Instrument...]

     Bankfile     is the name or path of a BNK or IBK instrument
                  bankfile.  It will be created if appropriate.

     Instrument   is the name of an instrument or the name or path of
                  a .INS or .SBI instrument file.  


 Options:  
     Option letters are case insensitive and may be preceeded by 
     either - or /.  They specify the operations to perform.

     -A     append the specified instruments (INS or SBI files) to the
            named bank file.  Wildcards (* and ?) may be used to select
            the instrument files.  The bank file is created if it does 
            not exist.  Duplicate instrument names in the bank file are
            not updated unless the -U option also appears.

     -U     update the specified existing instruments in the named bank 
            file.  Wildcards are allowed.  Specified instruments which
            do not exist are not added unless the -A option also appears.

     -M     move the specified instruments to the named bank file.
            After a sucessful move, the instrument file is deleted.
            -M implies both Append and Update wildcards are allowed.

     -D     delete and discard the named instruments from the bank file.
            This can be used with the -X option to remove an instrument
            from a bank file.

     -X     extract the named instruments from the bank file.  The type
            of instrument file to create is determined from the filename
            suffix.  

     -F     Find and list duplicate instruments in a Bank file or between
            files.  Names are ignored -- only parameters are compared.
            (not implemented)

     -L     List the instrument names in a single column.  This option
            can be used to provide input to various command line filters.

     -V     List the names of the instruments contained in the bank file.
            The instruments are formatted eight names to a line in the
            same order they are encountered in the bank file.  For a BNK
            file, they will be sorted alphabetically; for a IBK bank,
            they are presented in the order they were appended.  This is
            also the order of increasing MIDI program change numbers.
          
     -S     Show parameters
          
     -T     translate from one file type to another.  For this option the
            first named file is the source and the second is the target.
            This is the only option that will operate between instrument
            files as well as between bank files.  If the source file is
            a BNK containing more instruments than will fit in the target
            IBK bank, an interactive query mode is entered, allowing the 
            selection of instruments.  The limit for an IBK bank file is 
            128 instruments:  one for each possible MIDI program change.  

     -I FName   Used with translate to specify an instrument file list.

     -?     display brief help information.


