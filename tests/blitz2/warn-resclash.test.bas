; warn-resclash: the compiler warning "Clash in Residents" of the options
; load: two residents both define #c (r1: 1, r2: 2). The warning is the
; one entry of compile.warnings (`- - Clash in Residents: #c`); the
; compile goes on and #c is the first resident's, 1.
!TestCase{first_value}
  !CheckEq{#c,1,"c"}
!EndTestCase
