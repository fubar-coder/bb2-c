; audiolib-diskplay-auddat: an 8SVX with a BODY of 100 bytes (no multiple of
; the DiskBuffer of the test), silence, 500 samples per second: the word
; that a write to AUDxDAT plays lasts 4 ms
form 8SVX
chunk VHDR
l 100 0 0               ; one shot, repeat, samples per cycle
w 500                   ; samples per second
b 1 0                   ; octaves, no compression
l $10000                ; volume 1.0
end
chunk BODY
fill 100 0
end
end
