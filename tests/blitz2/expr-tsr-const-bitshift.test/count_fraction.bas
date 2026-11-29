; expr-tsr-const-bitshift.test/count_fraction.bas: a constant count whose
; value is not whole is refused (Q-B)
l.l=100000
r.l=l ASR (3/2.0)
NPrint r
End
