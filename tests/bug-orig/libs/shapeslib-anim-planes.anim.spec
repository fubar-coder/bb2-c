; shapeslib-anim-planes: an ANIM5 of 16 x 1 pixels with 9 planes;
; frame 0 an uncompressed ILBM (plane 0 $0102, plane 1 $0304 ... plane 8
; $1112), then one delta frame whose DLTA has 16 longs of 0 (no plane
; changes)
form ANIM
form ILBM
chunk BMHD
w 16 1                  ; width, height
w 0 0                   ; position
b 9 0 0 0               ; planes, masking, compression, pad
w 0                     ; transparent colour
b 10 11                 ; aspect
w 320 200               ; page size
end
chunk BODY
b $01 $02 $03 $04 $05 $06 $07 $08 ; row 0: planes 0-3
b $09 $0A $0B $0C $0D $0E $0F $10 ; planes 4-7
b $11 $12               ; plane 8
end
end
form ILBM
chunk ANHD
b 5 0                   ; operation 5, mask
w 16 1 0 0              ; width, height, position
l 0 1                   ; abstime, reltime
b 1 0                   ; interleave, pad
l 0                     ; bits
fill 16 0
end
chunk DLTA
fill 64 0               ; 16 plane offsets of 0: no plane changes
end
end
end
