; helptext-file - the help text of a library token read from blitz2:acidlibs
; (#1368, change acidlibs-on-demand): blitz2 keeps the headers of acidlibs
; and deflibs without their help texts, and the editor's Help key asks the
; compiler for the text of a token whose text in the token list is empty
; (b2_helptext). tedstub's help= steps ask as the Help key does, between
; command lines that change the file (helptext-file.test.toml): with the
; file as loaded the text comes from the file (here, and deflib: a token of
; deflibs, whose code stays in memory); renamed away there is
; none and the editor shows the name alone (gone); renamed back it is there
; again (there); with another date there is none (changed), and after
; RELOAD ALL LIBS the text of the file loaded again (reloaded).
; Correct: here, there and reloaded "file Expression[,Expression...]",
; deflib "file (resource,iCRBit,interrupt)", gone
; and changed "none"; the driver compiles.
!TestCase{helptext}
  !CheckEq{1,1,"driver"}
!EndTestCase
