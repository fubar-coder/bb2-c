; animlib-delta-count-zero-eor: an ANIM of 16 x 1 pixels, one plane, EOR
; deltas (ANHD bits 2), one DLTA (plane 0 at offset 64, the other 15
; plane offsets 0): column 0: one op, a run (0) of count 0, value $FF;
; column 1: no op
form ANIM
form ILBM
chunk BMHD
w 16 1                  ; width, height
w 0 0                   ; position
b 1 0 1 0               ; planes, masking, compression (ByteRun1), pad
w 0                     ; transparent colour
b 10 11                 ; aspect
w 16 1                  ; page size
end
chunk BODY
b 1 0 0                 ; literal run of 2 bytes
end
end
form ILBM
chunk ANHD
b 5                     ; operation 5 (ByteVertical)
fill 19 0
l 2                     ; bits: EOR
fill 16 0
end
chunk DLTA
l 64                    ; plane 0: its ops at offset 64
fill 60 0               ; planes 1-15: none
b 1 0 0 $FF             ; column 0: one op, run, count 0, value $FF
b 0                     ; column 1: no op
end
end
end
