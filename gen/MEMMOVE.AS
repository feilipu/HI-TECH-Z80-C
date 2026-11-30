;	memmove(dest, src, n) returns dest
;	ldir when dest is at or below src. lddr when dest is above src.
;	a zero count copies nothing.

	global	_memmove
	psect	text

_memmove:
	ld	hl,6
	add	hl,sp
	ld	c,(hl)
	inc	hl
	ld	b,(hl)		;count
	ld	hl,2
	add	hl,sp
	ld	e,(hl)
	inc	hl
	ld	d,(hl)		;dest
	ld	hl,4
	add	hl,sp
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a		;src
	push	de		;original dest
	ld	a,b
	or	c
	jr	z,2f
	push	hl
	or	a
	sbc	hl,de		;src - dest
	pop	hl
	jr	c,1f		;dest above src
	ldir
	jr	2f
1:
	add	hl,bc
	dec	hl
	ex	de,hl
	add	hl,bc
	dec	hl
	ex	de,hl
	lddr
2:
	pop	hl
	ret
