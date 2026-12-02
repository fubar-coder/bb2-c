; shapeslib-anim-delta-bounds-unique: an ANIM5 of 16 x 2 pixels, two
; planes; frame 0 an uncompressed ILBM (plane 0 $0102 $0506, plane 1
; $0304 $0708), then one delta frame (interleave 1) whose plane 0 column 0
; writes 4 unique bytes $A1 $A2 $A3 $A4 - the plane has only 2 rows, so
; bytes 3 and 4 would write into plane 1 - followed by an op for column 1
form ANIM
form ILBM
chunk BMHD
w 16 2                  ; width, height
w 0 0                   ; position
b 2 0 0 0               ; planes, masking, compression, pad
w 0                     ; transparent colour
b 10 11                 ; aspect
w 320 200               ; page size
end
chunk BODY
b $01 $02 $03 $04       ; row 0: plane 0, plane 1
b $05 $06 $07 $08       ; row 1: plane 0, plane 1
end
end
form ILBM
chunk ANHD
b 5 0                   ; operation 5, mask
w 16 2 0 0              ; width, height, position
l 0 1                   ; abstime, reltime
b 1 0                   ; interleave, pad
l 0                     ; bits
fill 16 0
end
chunk DLTA
l 64                    ; plane 0
fill 60 0               ; planes 1-15: none
b 1 $84 $A1 $A2 $A3 $A4 ; column 0: 4 unique bytes
b 1 $81 $BB             ; column 1: 1 unique byte $BB
end
end
end
