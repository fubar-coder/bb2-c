; expr-lsr-long (#1244) - LSR and ASR of a whole left operand.  The typing
; pass shifted a Byte or Word left operand of LSR in its own width (lsr.b,
; lsr.w), so a negative Byte or Word value, or a hex mask whose value is a
; Byte ($FFFFFFFF is -1), lost its upper bits: rl.l=$FFFFFFFF LSR 4 gave
; 15, NPrint -8 LSR 1 32764, x.w=w LSR 3 with w.w=-3 8191.
; A port bug of the expression typing, not of the original.
; Correct (spec compiler/expression-types, "A shift keeps the type of its
; left operand"): a whole left operand of any notation (decimal, $, %, a
; named constant, On, True; a Byte, Word or Long variable) is converted to
; a Long and shifted in 32 bits, as the original (blitz2.s:9547 shpoke):
; the values of blitz2 1.95.  ASR gives the same value in either width.  A
; Quick left operand keeps its rules (LSR on the 16.16 bits), and so does
; the shift exception under a Quick destination.
!TestBatchInit
  vw.w=3 : w.w=-3 : b.b=-8
  rl.l=0 : x.w=0 : rb.b=0
  #kn=$FFFFFFFF
!EndTestBatchInit

!TestCase{issue_lines}
  rl=$FFFFFFFF LSR 4
  !CheckEq{rl,268435455,"hex_mask"}
  rl=-1 LSR 4
  !CheckEq{rl,268435455,"minus_one"}
  rl=($FFFFFFFF LSR 28)+vw
  !CheckEq{rl,18,"hex_mask_in_a_sum"}
  rl=#kn LSR 4
  !CheckEq{rl,268435455,"named_constant"}
  x=w LSR 3
  !CheckEq{x,-1,"word_under_a_word"}
  rl=$FFFF0000 LSR 4
  !CheckEq{rl,268431360,"long_mask"}
!EndTestCase

!TestCase{print_issue_lines}
  NPrint -8 LSR 1
  NPrint b LSR 1
  NPrint w LSR 1
!EndTestCase

!TestCase{notations}
  rl=On LSR 4
  !CheckEq{rl,268435455,"on"}
  rl=True LSR 4
  !CheckEq{rl,268435455,"true"}
  rl=-3 LSR 2
  !CheckEq{rl,1073741823,"decimal"}
  rl=%11111111111111111111111111111111 LSR 4
  !CheckEq{rl,268435455,"binary"}
  rl=%1111111111111111 LSR 4
  !CheckEq{rl,4095,"binary_positive"}
!EndTestCase

!TestCase{variables}
  rb=b LSR 1
  !CheckEq{rb,-4,"byte_under_a_byte"}
  rl=b LSR 1
  !CheckEq{rl,2147483644,"byte_under_a_long"}
  rl=(b LSR 1)+vw
  !CheckEq{rl,2147483647,"byte_in_a_sum"}
  rl=w LSR 3
  !CheckEq{rl,536870911,"word_under_a_long"}
!EndTestCase

!TestCase{asr_whole}
  rl=b ASR 1
  !CheckEq{rl,-4,"byte"}
  x=w ASR 1
  !CheckEq{x,-2,"word"}
  rl=w ASR 40
  !CheckEq{rl,-1,"word_count_40"}
  rl=-8 ASR 1
  !CheckEq{rl,-4,"constant"}
!EndTestCase

!TestCase{print_asr}
  NPrint b ASR 1
  NPrint w ASR 1
!EndTestCase

!TestCase{conditions_and_operands}
  Dim a(20)
  a(0)=7 : a(15)=42
  rl=0
  If (w LSR 3)>8191 Then rl=1
  !CheckEq{rl,1,"if_compare"}
  rl=((w LSR 3)=8191)
  !CheckEq{rl,0,"comparison"}
  rl=a(b LSR 28)
  !CheckEq{rl,42,"array_index"}
!EndTestCase

!TestCase{print_parameter}
  NPrint Str$(w LSR 3)
!EndTestCase

!TestCase{print_quick_unchanged}
  q.q=3 : qn.q=-1.5
  NPrint q LSR 1
  NPrint qn LSR 1
  NPrint qn ASR 1
!EndTestCase

!TestCase{quick_destination_unchanged}
  vb.b=-3
  xq.q=vb LSR 3
  !CheckQEq{xq,8191.625,"shift_exception_byte"}
  xq=w LSR 3
  !CheckQEq{xq,8191.625,"shift_exception_word"}
  xq=1 LSR 7
  !CheckQEq{xq,0.0078125,"shift_exception_constant"}
!EndTestCase
