; helptext-kept - the headers of acidlibs and deflibs as in the file (change
; acidlibs-on-demand): blitz2 keeps them without their help texts; tedstub's
; test option helptexts=keep (b2_keephelp, before the libraries are loaded)
; keeps the help texts, so that a compile with the headers as in the file
; stays tested (helptext-kept.test.toml). The help= step shows the help
; text in the token list.
; Correct: the driver compiles; kept "list Expression[,Expression...]".
!TestCase{kept}
  !CheckEq{1,1,"driver"}
!EndTestCase
