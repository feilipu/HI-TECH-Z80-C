	psect	text
	global	rcsv, cret, _rindex

_rindex:
	call	rcsv

	ld	bc,1		;closing nul is part of the string
	jr	5f
6:
	inc	hl
	inc	bc
5:
	ld	a,(hl)
	or	a
	jr	nz,6b
	ld	a,e
	cpdr
	inc	hl
	jp	z,cret
	ld	hl,0
	jp	cret
