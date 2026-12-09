; select-case-q48-fine-fraction (#1323) - a Case constant with a point
; beyond the Quick range under a Select of a 48.16 value is a 48.16
; constant of its written value, also with a fraction finer than 1/2
; (#1250; spec compiler/expression-types). The port computed its 48.16
; value as n*65536/d, n/d the Quick-class value; from 2^47 on (beyond 2^31
; for 2147483648.00002, (2^47+1)/65536; beyond 2^45 for .25, 2^46 for .5)
; the product n*65536 overflowed, the Case was compared in Float (24-bit
; mantissa), and neighbouring values matched. The .5 Cases below 2^46
; never overflowed: the controls. blitz2 1.95 and 2.10 refuse a literal
; with a point whose whole part is 8388608 or more, so the test runs in
; the port only. r is 1 for a match, 2 for Default.

!TestCase{beyond_2_31}
  lb.l=2147483647 : q.q=1 : k.l=1 : r.w=0
  Select lb*q+k
    Case 2147483648.00002 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"fine"}
  Select lb*q+k
    Case 2147483649.00002 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"fine_next"}
  e.q=0.0000152587890625
  Select lb*q+k+e
    Case 2147483648.0000152587890625 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"fine_equal"}
  e=0.5
  Select lb*q+k+e
    Case 2147483648.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"half_equal"}
  Select lb*q+k
    Case 2147483648.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"half"}
!EndTestCase

!TestCase{beyond_2_45}
  lb.l=2147483647 : q.q=32767 : k.l=1 : e.q=0 : r.w=0
  Select lb*q+k
    Case 70366596661250.25 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"quarter"}
  e=0.25
  Select lb*q+k+e
    Case 70366596661250.25 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"quarter_equal"}
  e=0.5
  Select lb*q+k+e
    Case 70366596661250.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"half_equal"}
  Select lb*q+k
    Case 70366596661250.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"half"}
!EndTestCase

!TestCase{beyond_2_46}
  lb.l=2147483647 : q.q=32767 : k.l=32769 : e.q=0 : r.w=0
  Select lb*q+lb+k
    Case 70368744177664.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"half"}
  e=0.5
  Select lb*q+lb+k+e
    Case 70368744177664.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"half_next"}
  k=32768
  Select lb*q+lb+k+e
    Case 70368744177664.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"half_equal"}
!EndTestCase
