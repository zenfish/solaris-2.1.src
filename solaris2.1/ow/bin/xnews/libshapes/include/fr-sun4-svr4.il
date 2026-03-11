
	.inline	vfradd,8
	addcc	%o0,%o1,%o0
	bvc	1f
	sethi	%hi(fract_overflows),%o2
	ldsh	[%o2+%lo(fract_overflows)],%o3
	inc	%o3
	sth	%o3,[%o2+%lo(fract_overflows)]
	mov	0,%o0
1:
	.end

	.inline	vfrsub,8
	subcc	%o0,%o1,%o0
	bvc	1f
	sethi	%hi(fract_overflows),%o2
	ldsh	[%o2+%lo(fract_overflows)],%o3
	inc	%o3
	sth	%o3,[%o2+%lo(fract_overflows)]
	mov	0,%o0
1:
	.end
