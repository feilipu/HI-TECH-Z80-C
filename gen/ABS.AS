;	abs(i) returns the absolute value of i

	global	_abs,_labs

	psect	text
_abs:
	pop	de		;Return address
	pop	hl
	push	hl
	push	de
	bit	7,h		;Negative?
	ret	z		;no, leave alone
	ex	de,hl
	ld	hl,0
	or	a		;Clear carry
	sbc	hl,de
	ret
_labs:
	pop	bc		;return address
	pop	de		;low word
	pop	hl		;high word
	push	hl
	push	de
	push	bc
	bit	7,h		;negative?
	ret	z
	push	hl
	ld	hl,0
	or	a		;clear carry
	sbc	hl,de
	ex	de,hl
	pop	bc
	ld	hl,0
	sbc	hl,bc
	ret
