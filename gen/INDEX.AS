	psect	text
	global	rcsv, cret, _index

_index:	call	rcsv

	jr	3f
1:
	inc	hl
3:
	ld	a,(hl)
	cp	e		;match first, e may be zero
	jp	z,cret
	or	a
	jr	nz,1b
	ld	hl,0
	jp	cret
