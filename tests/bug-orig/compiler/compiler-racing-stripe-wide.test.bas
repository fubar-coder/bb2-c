; compiler-racing-stripe-wide (#980) - while compiling from the editor the
; compiler XORs its progress bar ("racing stripe") into plane 0 of TED's
; screen (comdata+36): the main bar in rows 0 and 9, the bars of include
; levels 1 to 3 in rows 1 to 3 and 8 to 6. The offset of row 9 is
; 9 * bytes per row (comdata+92), kept and added as a signed word: from
; 3641 bytes per row the compiler writes about 28 KB before the bitmap.
; Here tedstub gives a bitmap of 4000 bytes per row with 49152 guard bytes
; before and after it; the program has more lines than the bar has cells
; and three nested includes, so every bar moves. The driver's job j000
; compiles it, the jobline job j001 again behind progress=on (TED-C's
; progress call, comdata+98/102, announced to the original; the port's
; compiler always calls it); their blocks of tedstub's log are
; compile.log.j000 and compile.log.j001.
; Correct: the guards are untouched in both jobs; the compiler reports the
; cells the original XORs through the progress call and nothing else: in
; each of the two passes every cell of the main bar (73 for the 640 pixel
; window) and one cell per include line (11, 7 and 4 lines). The stub logs
; the calls per cell and the fullest picture of its bitmap (2nd pass undoes).
!TestCase{racing_stripe_wide}
  Include "inc1.bb2"
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  a=a+1
  !CheckEq{a+b+c+d,97,"sum"}
!EndTestCase
