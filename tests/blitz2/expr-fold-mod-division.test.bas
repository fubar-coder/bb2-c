; expr-fold-mod-division (#1229) - a Mod over a whole-number division of
; two constants takes the whole quotient, as its variable form.  The fold
; kept the division of two constants as an exact fraction (7/-3 as -7/3)
; and took the exact Mod with it: (7/-3) Mod 3 gave 0 and 100 Mod (7/3) 2.
; Correct (spec compiler/expression-types, "A constant expression gives
; the value of its variable form", the scenario "Mod over a division
; (#1229)"): the division of two whole numbers is whole (towards zero, -2
; and 2), then Mod (the floor Mod): 1 and 0, as with variables of the
; constants' types and as the original.  Under a Quick destination too:
; the whole-division exception does not reach through Mod.
!TestCase{under_destinations}
  b7.b=7 : b3.b=3 : b100.b=100
  xl.l=(7/-3) Mod 3
  !CheckEq{xl,1,"x_long_constants"}
  yl.l=(b7/-b3) Mod b3
  !CheckEq{yl,1,"y_long_variables"}
  xl=100 Mod (7/3)
  !CheckEq{xl,0,"x2_long_constants"}
  yl=b100 Mod (b7/b3)
  !CheckEq{yl,0,"y2_long_variables"}
  xq.q=(7/-3) Mod 3
  !CheckQEq{xq,1,"x_quick_constants"}
  yq.q=(b7/-b3) Mod b3
  !CheckQEq{yq,1,"y_quick_variables"}
  xq=100 Mod (7/3)
  !CheckQEq{xq,0,"x2_quick_constants"}
  yq=b100 Mod (b7/b3)
  !CheckQEq{yq,0,"y2_quick_variables"}
!EndTestCase

!TestCase{printed}
  b7.b=7 : b3.b=3 : b100.b=100
  NPrint (7/-3) Mod 3
  NPrint (b7/-b3) Mod b3
  NPrint 100 Mod (7/3)
  NPrint b100 Mod (b7/b3)
!EndTestCase
