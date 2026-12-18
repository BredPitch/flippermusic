	.text
	.syntax unified
	.eabi_attribute	67, "2.09"	@ Tag_conformance
	.cpu	cortex-m4
	.eabi_attribute	6, 13	@ Tag_CPU_arch
	.eabi_attribute	7, 77	@ Tag_CPU_arch_profile
	.eabi_attribute	8, 0	@ Tag_ARM_ISA_use
	.eabi_attribute	9, 2	@ Tag_THUMB_ISA_use
	.fpu	fpv4-sp-d16
	.eabi_attribute	27, 1	@ Tag_ABI_HardFP_use
	.eabi_attribute	36, 1	@ Tag_FP_HP_extension
	.eabi_attribute	34, 0	@ Tag_CPU_unaligned_access
	.eabi_attribute	17, 1	@ Tag_ABI_PCS_GOT_use
	.eabi_attribute	20, 1	@ Tag_ABI_FP_denormal
	.eabi_attribute	21, 0	@ Tag_ABI_FP_exceptions
	.eabi_attribute	23, 3	@ Tag_ABI_FP_number_model
	.eabi_attribute	24, 1	@ Tag_ABI_align_needed
	.eabi_attribute	25, 1	@ Tag_ABI_align_preserved
	.eabi_attribute	28, 1	@ Tag_ABI_VFP_args
	.eabi_attribute	38, 1	@ Tag_ABI_FP_16bit_format
	.eabi_attribute	18, 4	@ Tag_ABI_PCS_wchar_t
	.eabi_attribute	26, 2	@ Tag_ABI_enum_size
	.eabi_attribute	14, 0	@ Tag_ABI_PCS_R9_use
	.file	"dsp2.c"
	.globl	m_kick                          @ -- Begin function m_kick
	.p2align	2
	.type	m_kick,%function
	.code	16                              @ @m_kick
	.thumb_func
m_kick:
	.fnstart
@ %bb.0:
	vldr	s0, [r1, #36]
	vldr	s2, .LCPI0_0
	vldr	s4, .LCPI0_1
	vmul.f32	s2, s0, s2
	vldr	s6, .LCPI0_2
	vadd.f32	s2, s2, s4
	vdiv.f32	s2, s2, s6
	vldr	s4, [r1, #40]
	movs	r2, #0
	vmul.f32	s0, s0, s4
	vldr	s4, [r1, #44]
	vstr	s0, [r1, #36]
	str	r2, [r1, #4]
	vadd.f32	s0, s2, s4
	vmov.f32	s2, #-1.000000e+00
	vmov.f32	s4, #1.000000e+00
	vadd.f32	s2, s0, s2
	vcmp.f32	s0, s4
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s2, s0
	vldr	s0, .LCPI0_3
	vstr	s2, [r1, #44]
	vmul.f32	s0, s2, s0
	vcvt.s32.f32	s2, s0
	vmov	r3, s2
	add.w	r0, r0, r3, lsl #2
	addw	r0, r0, #1660
	vldr	s4, [r0]
	vldr	s8, [r0, #4]
	vldr	s6, [r1, #20]
	vldr	s10, [r1, #28]
	ldrd	r0, r3, [r1, #8]
	vcvt.f32.s32	s2, s2
	vsub.f32	s8, s8, s4
	vsub.f32	s0, s0, s2
	vmul.f32	s10, s6, s10
	adds	r0, #1
	vmul.f32	s0, s8, s0
	vstr	s10, [r1, #20]
	cmp	r0, r3
	str	r0, [r1, #8]
	it	hs
	strbhs	r2, [r1]
	vadd.f32	s0, s0, s4
	vldr	s2, .LCPI0_4
	vmul.f32	s0, s6, s0
	vldr	s4, [r1, #16]
	vmul.f32	s0, s0, s2
	vmul.f32	s0, s0, s4
	bx	lr
	.p2align	2
@ %bb.1:
.LCPI0_0:
	.long	0x42dc0000                      @ float 110
.LCPI0_1:
	.long	0x42480000                      @ float 50
.LCPI0_2:
	.long	0x46742400                      @ float 15625
.LCPI0_3:
	.long	0x43800000                      @ float 256
.LCPI0_4:
	.long	0x3f8ccccd                      @ float 1.10000002
.Lfunc_end0:
	.size	m_kick, .Lfunc_end0-m_kick
	.cantunwind
	.fnend
                                        @ -- End function
	.p2align	2                               @ -- Begin function drum_sample
	.type	drum_sample,%function
	.code	16                              @ @drum_sample
	.thumb_func
drum_sample:
	.fnstart
@ %bb.0:
	ldr	r2, [r1, #4]
	cmp	r2, #3
	bhi.w	.LBB1_8
@ %bb.1:
.LCPI1_13:
	tbb	[pc, r2]
@ %bb.2:
.LJTI1_0:
	.byte	(.LBB1_3-(.LCPI1_13+4))/2
	.byte	(.LBB1_7-(.LCPI1_13+4))/2
	.byte	(.LBB1_4-(.LCPI1_13+4))/2
	.byte	(.LBB1_5-(.LCPI1_13+4))/2
	.p2align	1
.LBB1_3:
	vldr	s0, [r1, #36]
	vldr	s2, .LCPI1_9
	vldr	s4, .LCPI1_10
	vmul.f32	s2, s0, s2
	vldr	s6, .LCPI1_11
	vadd.f32	s2, s2, s4
	vdiv.f32	s2, s2, s6
	vldr	s6, [r1, #40]
	vldr	s4, [r1, #20]
	vmul.f32	s0, s0, s6
	vldr	s6, [r1, #44]
	vstr	s0, [r1, #36]
	vldr	s8, [r1, #28]
	vadd.f32	s0, s2, s6
	vmov.f32	s2, #-1.000000e+00
	vmov.f32	s6, #1.000000e+00
	vadd.f32	s2, s0, s2
	vcmp.f32	s0, s6
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s2, s0
	vldr	s0, .LCPI1_7
	vstr	s2, [r1, #44]
	vmul.f32	s0, s2, s0
	vcvt.s32.f32	s2, s0
	vmov	r2, s2
	add.w	r0, r0, r2, lsl #2
	addw	r0, r0, #1660
	vcvt.f32.s32	s6, s2
	vldr	s2, [r0]
	vldr	s10, [r0, #4]
	vsub.f32	s0, s0, s6
	vsub.f32	s6, s10, s2
	vmul.f32	s0, s6, s0
	vadd.f32	s0, s0, s2
	vldr	s2, .LCPI1_12
	vmul.f32	s0, s4, s0
	vmul.f32	s2, s0, s2
	vmul.f32	s0, s4, s8
	vstr	s0, [r1, #20]
	b	.LBB1_11
.LBB1_4:
	ldr.w	r2, [r0, #1656]
	vldr	s2, .LCPI1_3
	eor.w	r2, r2, r2, lsl #13
	eor.w	r2, r2, r2, lsr #17
	eor.w	r2, r2, r2, lsl #5
	vmov	s0, r2
	vcvt.f32.s32	s0, s0
	vldr	s8, [r1, #48]
	vmul.f32	s0, s0, s2
	vldr	s2, [r1, #68]
	vldr	s10, [r1, #52]
	vmul.f32	s8, s8, s0
	vldr	s12, [r1, #60]
	vadd.f32	s2, s8, s2
	vmul.f32	s8, s2, s12
	vmul.f32	s10, s10, s0
	vldr	s12, [r1, #72]
	vsub.f32	s8, s10, s8
	vadd.f32	s8, s12, s8
	vldr	s10, [r1, #64]
	vldr	s12, [r1, #56]
	vmul.f32	s10, s2, s10
	vmul.f32	s0, s12, s0
	vldr	s4, [r1, #24]
	vsub.f32	s0, s0, s10
	vldr	s6, [r1, #32]
	vstr	s0, [r1, #72]
	vldr	s0, .LCPI1_5
	vmul.f32	s2, s2, s4
	vmul.f32	s2, s2, s0
	vmul.f32	s0, s4, s6
	str.w	r2, [r0, #1656]
	vstr	s8, [r1, #68]
	vstr	s0, [r1, #24]
	b	.LBB1_11
.LBB1_5:
	.save	{r4, r5, r7, lr}
	push	{r4, r5, r7, lr}
	.setfp	r7, sp, #8
	add	r7, sp, #8
	ldr	r2, [r1, #8]
	lsrs	r3, r2, #2
	cmp	r3, #116
	bhi.w	.LBB1_9
@ %bb.6:
	uxth	r3, r2
	lsrs	r3, r3, #2
	movw	r5, #3361
	muls	r3, r5, r3
	lsrs	r3, r3, #17
	movs	r5, #156
	mls	r2, r3, r5, r2
	vldr	s2, .LCPI1_1
	uxth	r2, r2
	vmov	s0, r2
	vcvt.f32.u32	s0, s0
	vdiv.f32	s1, s0, s2
	vldr	s0, .LCPI1_2
	mov	r4, r1
	mov	r5, r0
	bl	powf
	mov	r0, r5
	mov	r1, r4
	b	.LBB1_10
.LBB1_7:
	vldr	s2, [r1, #44]
	vldr	s6, .LCPI1_6
	vmov.f32	s10, #1.000000e+00
	vadd.f32	s2, s2, s6
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s6, s2, s6
	vcmp.f32	s2, s10
	vldr	s0, [r1, #20]
	vldr	s4, [r1, #48]
	vldr	s8, [r1, #52]
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s6, s2
	vldr	s2, .LCPI1_7
	vstr	s6, [r1, #44]
	vmul.f32	s2, s6, s2
	vcvt.s32.f32	s6, s2
	vmov	r2, s6
	add.w	r2, r0, r2, lsl #2
	addw	r2, r2, #1660
	vcvt.f32.s32	s10, s6
	vldr	s6, [r2]
	vldr	s12, [r2, #4]
	ldr.w	r2, [r0, #1656]
	vsub.f32	s2, s2, s10
	eor.w	r2, r2, r2, lsl #13
	vsub.f32	s10, s12, s6
	eor.w	r2, r2, r2, lsr #17
	vmul.f32	s2, s10, s2
	eor.w	r2, r2, r2, lsl #5
	vadd.f32	s2, s2, s6
	vmov	s6, r2
	vldr	s10, .LCPI1_3
	vcvt.f32.s32	s6, s6
	vmul.f32	s6, s6, s10
	vldr	s10, [r1, #68]
	vmul.f32	s4, s4, s6
	vldr	s12, [r1, #60]
	vadd.f32	s4, s4, s10
	vmul.f32	s10, s4, s12
	vmul.f32	s8, s8, s6
	vldr	s12, [r1, #72]
	vsub.f32	s8, s8, s10
	vadd.f32	s8, s12, s8
	vldr	s10, [r1, #64]
	vldr	s12, [r1, #56]
	vmul.f32	s10, s4, s10
	vmul.f32	s6, s12, s6
	vsub.f32	s6, s6, s10
	vstr	s6, [r1, #72]
	vldr	s6, [r1, #24]
	vldr	s12, .LCPI1_8
	vmul.f32	s2, s0, s2
	vmul.f32	s4, s4, s6
	vmov.f32	s10, #7.500000e-01
	vmul.f32	s4, s4, s10
	vmul.f32	s2, s2, s12
	vstr	s8, [r1, #68]
	vldr	s8, [r1, #28]
	vadd.f32	s2, s2, s4
	vldr	s4, [r1, #32]
	vmul.f32	s0, s0, s8
	vmul.f32	s4, s6, s4
	str.w	r2, [r0, #1656]
	vstr	s0, [r1, #20]
	vstr	s4, [r1, #24]
	b	.LBB1_11
.LBB1_8:
	vldr	s2, .LCPI1_0
	b	.LBB1_11
.LBB1_9:
	vldr	s0, [r1, #24]
	vldr	s2, [r1, #32]
	vmul.f32	s2, s0, s2
	vstr	s2, [r1, #24]
.LBB1_10:
	ldr.w	r2, [r0, #1656]
	vldr	s4, .LCPI1_3
	eor.w	r2, r2, r2, lsl #13
	eor.w	r2, r2, r2, lsr #17
	eor.w	r2, r2, r2, lsl #5
	vmov	s2, r2
	vcvt.f32.s32	s2, s2
	vldr	s6, [r1, #48]
	vmul.f32	s2, s2, s4
	vldr	s4, [r1, #68]
	vldr	s8, [r1, #52]
	vldr	s12, [r1, #60]
	vmul.f32	s6, s6, s2
	vadd.f32	s4, s6, s4
	vmul.f32	s6, s4, s12
	vmul.f32	s8, s8, s2
	vldr	s10, [r1, #56]
	vsub.f32	s6, s8, s6
	vldr	s8, [r1, #72]
	vldr	s12, [r1, #64]
	vadd.f32	s6, s8, s6
	vmul.f32	s8, s4, s12
	vmul.f32	s2, s10, s2
	vsub.f32	s2, s2, s8
	vstr	s2, [r1, #72]
	vldr	s2, .LCPI1_4
	vmul.f32	s0, s0, s4
	vmul.f32	s2, s0, s2
	str.w	r2, [r0, #1656]
	vstr	s6, [r1, #68]
	pop.w	{r4, r5, r7, lr}
.LBB1_11:
	ldrd	r0, r2, [r1, #8]
	adds	r0, #1
	cmp	r0, r2
	str	r0, [r1, #8]
	itt	hs
	movhs	r0, #0
	strbhs	r0, [r1]
	vldr	s0, [r1, #16]
	vmul.f32	s0, s2, s0
	bx	lr
	.p2align	2
@ %bb.12:
.LCPI1_0:
	.long	0x00000000                      @ float 0
.LCPI1_1:
	.long	0xc27a0001                      @ float -62.5000038
.LCPI1_2:
	.long	0x402df854                      @ float 2.71828175
.LCPI1_3:
	.long	0x30000000                      @ float 4.65661287E-10
.LCPI1_4:
	.long	0x3fcccccd                      @ float 1.60000002
.LCPI1_5:
	.long	0x3f333333                      @ float 0.699999988
.LCPI1_6:
	.long	0x3c41fc8f                      @ float 0.0118399998
.LCPI1_7:
	.long	0x43800000                      @ float 256
.LCPI1_8:
	.long	0x3f0ccccd                      @ float 0.550000012
.LCPI1_9:
	.long	0x42dc0000                      @ float 110
.LCPI1_10:
	.long	0x42480000                      @ float 50
.LCPI1_11:
	.long	0x46742400                      @ float 15625
.LCPI1_12:
	.long	0x3f8ccccd                      @ float 1.10000002
.Lfunc_end1:
	.size	drum_sample, .Lfunc_end1-drum_sample
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_snare                         @ -- Begin function m_snare
	.p2align	2
	.type	m_snare,%function
	.code	16                              @ @m_snare
	.thumb_func
m_snare:
	.fnstart
@ %bb.0:
	vldr	s2, [r1, #44]
	vldr	s4, .LCPI2_0
	vmov.f32	s6, #1.000000e+00
	vadd.f32	s2, s2, s4
	vmov.f32	s4, #-1.000000e+00
	movs	r2, #1
	vadd.f32	s4, s2, s4
	vcmp.f32	s2, s6
	str	r2, [r1, #4]
	vldr	s0, [r1, #20]
	vldr	s10, [r1, #48]
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s4, s2
	vldr	s2, .LCPI2_1
	vstr	s4, [r1, #44]
	vmul.f32	s2, s4, s2
	vcvt.s32.f32	s4, s2
	vmov	r2, s4
	add.w	r2, r0, r2, lsl #2
	addw	r2, r2, #1660
	vldr	s6, [r2]
	vldr	s8, [r2, #4]
	ldr.w	r2, [r0, #1656]
	vldr	s1, .LCPI2_2
	eor.w	r2, r2, r2, lsl #13
	eor.w	r2, r2, r2, lsr #17
	eor.w	r2, r2, r2, lsl #5
	vmov	s14, r2
	vcvt.f32.s32	s14, s14
	vmul.f32	s14, s14, s1
	vldr	s1, [r1, #68]
	vldr	s12, [r1, #52]
	vmul.f32	s10, s10, s14
	vldr	s3, [r1, #60]
	vadd.f32	s10, s10, s1
	vmul.f32	s1, s10, s3
	vmul.f32	s12, s12, s14
	vldr	s3, [r1, #72]
	vsub.f32	s12, s12, s1
	vadd.f32	s12, s3, s12
	vldr	s1, [r1, #64]
	vldr	s3, [r1, #56]
	vmul.f32	s1, s10, s1
	vmul.f32	s14, s3, s14
	vsub.f32	s14, s14, s1
	vcvt.f32.s32	s4, s4
	str.w	r2, [r0, #1656]
	vstr	s12, [r1, #68]
	vstr	s14, [r1, #72]
	vldr	s12, [r1, #24]
	vldr	s14, [r1, #28]
	vldr	s1, [r1, #32]
	ldrd	r0, r2, [r1, #8]
	vsub.f32	s8, s8, s6
	vsub.f32	s2, s2, s4
	vmul.f32	s2, s8, s2
	vmul.f32	s14, s0, s14
	vmul.f32	s1, s12, s1
	adds	r0, #1
	vadd.f32	s2, s2, s6
	vldr	s6, .LCPI2_3
	vstr	s14, [r1, #20]
	vstr	s1, [r1, #24]
	cmp	r0, r2
	str	r0, [r1, #8]
	itt	hs
	movhs	r0, #0
	strbhs	r0, [r1]
	vmul.f32	s0, s0, s2
	vmul.f32	s2, s10, s12
	vmov.f32	s4, #7.500000e-01
	vmul.f32	s2, s2, s4
	vmul.f32	s0, s0, s6
	vldr	s4, [r1, #16]
	vadd.f32	s0, s0, s2
	vmul.f32	s0, s0, s4
	bx	lr
	.p2align	2
@ %bb.1:
.LCPI2_0:
	.long	0x3c41fc8f                      @ float 0.0118399998
.LCPI2_1:
	.long	0x43800000                      @ float 256
.LCPI2_2:
	.long	0x30000000                      @ float 4.65661287E-10
.LCPI2_3:
	.long	0x3f0ccccd                      @ float 0.550000012
.Lfunc_end2:
	.size	m_snare, .Lfunc_end2-m_snare
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_hat                           @ -- Begin function m_hat
	.p2align	2
	.type	m_hat,%function
	.code	16                              @ @m_hat
	.thumb_func
m_hat:
	.fnstart
@ %bb.0:
	ldr.w	r3, [r0, #1656]
	movs	r2, #2
	str	r2, [r1, #4]
	eor.w	r2, r3, r3, lsl #13
	eor.w	r2, r2, r2, lsr #17
	eor.w	r2, r2, r2, lsl #5
	vmov	s0, r2
	vldr	s2, .LCPI3_0
	vcvt.f32.s32	s0, s0
	vmul.f32	s4, s0, s2
	vldr	s2, [r1, #48]
	vldr	s8, [r1, #68]
	vmul.f32	s2, s2, s4
	vadd.f32	s2, s2, s8
	vldr	s8, [r1, #60]
	vldr	s10, [r1, #52]
	vmul.f32	s8, s2, s8
	vmul.f32	s10, s10, s4
	vldr	s12, [r1, #72]
	vsub.f32	s8, s10, s8
	vadd.f32	s8, s12, s8
	vldr	s10, [r1, #64]
	vldr	s12, [r1, #56]
	str.w	r2, [r0, #1656]
	vldr	s0, [r1, #24]
	vldr	s6, [r1, #32]
	vmul.f32	s10, s2, s10
	vmul.f32	s4, s12, s4
	ldrd	r0, r2, [r1, #8]
	vsub.f32	s4, s4, s10
	vstr	s4, [r1, #72]
	vmul.f32	s4, s0, s6
	adds	r0, #1
	vstr	s8, [r1, #68]
	vstr	s4, [r1, #24]
	cmp	r0, r2
	str	r0, [r1, #8]
	itt	hs
	movhs	r0, #0
	strbhs	r0, [r1]
	vmul.f32	s0, s2, s0
	vldr	s2, .LCPI3_1
	vldr	s4, [r1, #16]
	vmul.f32	s0, s0, s2
	vmul.f32	s0, s0, s4
	bx	lr
	.p2align	2
@ %bb.1:
.LCPI3_0:
	.long	0x30000000                      @ float 4.65661287E-10
.LCPI3_1:
	.long	0x3f333333                      @ float 0.699999988
.Lfunc_end3:
	.size	m_hat, .Lfunc_end3-m_hat
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_clap                          @ -- Begin function m_clap
	.p2align	2
	.type	m_clap,%function
	.code	16                              @ @m_clap
	.thumb_func
m_clap:
	.fnstart
@ %bb.0:
	.save	{r4, r5, r7, lr}
	push	{r4, r5, r7, lr}
	.setfp	r7, sp, #8
	add	r7, sp, #8
	mov	r4, r1
	ldr	r1, [r1, #8]
	mov	r5, r0
	lsrs	r0, r1, #2
	cmp	r0, #116
	mov.w	r0, #3
	str	r0, [r4, #4]
	bhi	.LBB4_2
@ %bb.1:
	uxth	r0, r1
	lsrs	r0, r0, #2
	movw	r2, #3361
	muls	r0, r2, r0
	lsrs	r0, r0, #17
	movs	r2, #156
	mls	r0, r0, r2, r1
	vldr	s2, .LCPI4_0
	uxth	r0, r0
	vmov	s0, r0
	vcvt.f32.u32	s0, s0
	vdiv.f32	s1, s0, s2
	vldr	s0, .LCPI4_1
	bl	powf
	ldr	r1, [r4, #8]
	b	.LBB4_3
.LBB4_2:
	vldr	s0, [r4, #24]
	vldr	s2, [r4, #32]
	vmul.f32	s2, s0, s2
	vstr	s2, [r4, #24]
.LBB4_3:
	ldr.w	r0, [r5, #1656]
	vldr	s4, .LCPI4_2
	eor.w	r0, r0, r0, lsl #13
	eor.w	r0, r0, r0, lsr #17
	eor.w	r0, r0, r0, lsl #5
	vmov	s2, r0
	vcvt.f32.s32	s2, s2
	vldr	s6, [r4, #48]
	vmul.f32	s4, s2, s4
	vldr	s2, [r4, #68]
	vldr	s8, [r4, #52]
	vldr	s12, [r4, #60]
	vmul.f32	s6, s6, s4
	vadd.f32	s2, s6, s2
	vmul.f32	s6, s2, s12
	vmul.f32	s8, s8, s4
	vldr	s10, [r4, #56]
	vsub.f32	s6, s8, s6
	vldr	s8, [r4, #72]
	vldr	s12, [r4, #64]
	str.w	r0, [r5, #1656]
	vadd.f32	s6, s8, s6
	vmul.f32	s8, s2, s12
	vmul.f32	s4, s10, s4
	ldr	r0, [r4, #12]
	vsub.f32	s4, s4, s8
	adds	r1, #1
	vstr	s6, [r4, #68]
	vstr	s4, [r4, #72]
	cmp	r1, r0
	str	r1, [r4, #8]
	itt	hs
	movhs	r0, #0
	strbhs	r0, [r4]
	vmul.f32	s0, s0, s2
	vldr	s2, .LCPI4_3
	vldr	s4, [r4, #16]
	vmul.f32	s0, s0, s2
	vmul.f32	s0, s0, s4
	pop	{r4, r5, r7, pc}
	.p2align	2
@ %bb.4:
.LCPI4_0:
	.long	0xc27a0001                      @ float -62.5000038
.LCPI4_1:
	.long	0x402df854                      @ float 2.71828175
.LCPI4_2:
	.long	0x30000000                      @ float 4.65661287E-10
.LCPI4_3:
	.long	0x3fcccccd                      @ float 1.60000002
.Lfunc_end4:
	.size	m_clap, .Lfunc_end4-m_clap
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_sine                          @ -- Begin function m_sine
	.p2align	2
	.type	m_sine,%function
	.code	16                              @ @m_sine
	.thumb_func
m_sine:
	.fnstart
@ %bb.0:
	vldr	s0, [r0, #8]
	vldr	s2, .LCPI5_0
	movs	r2, #2
	vmul.f32	s2, s0, s2
	str	r2, [r0, #24]
	movs	r2, #0
	vcvt.s32.f32	s4, s2
	str	r2, [r0, #16]
	vmov	r2, s4
	add.w	r1, r1, r2, lsl #2
	vcvt.f32.s32	s6, s4
	addw	r1, r1, #1660
	vsub.f32	s2, s2, s6
	vldr	s4, [r1]
	vldr	s6, [r1, #4]
	vldr	s8, [r0, #12]
	vsub.f32	s6, s6, s4
	vmul.f32	s2, s6, s2
	vadd.f32	s2, s2, s4
	vadd.f32	s0, s0, s8
	vmov.f32	s4, #-1.000000e+00
	vmov.f32	s6, #1.000000e+00
	vadd.f32	s4, s0, s4
	vcmp.f32	s0, s6
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s4, s0
	vldr	s0, .LCPI5_1
	vldr	s6, .LCPI5_2
	vmul.f32	s0, s2, s0
	vmul.f32	s0, s0, s6
	vstr	s4, [r0, #8]
	bx	lr
	.p2align	2
@ %bb.1:
.LCPI5_0:
	.long	0x43800000                      @ float 256
.LCPI5_1:
	.long	0x00000000                      @ float 0
.LCPI5_2:
	.long	0x3ee66666                      @ float 0.449999988
.Lfunc_end5:
	.size	m_sine, .Lfunc_end5-m_sine
	.cantunwind
	.fnend
                                        @ -- End function
	.p2align	2                               @ -- Begin function synth_sample
	.type	synth_sample,%function
	.code	16                              @ @synth_sample
	.thumb_func
synth_sample:
	.fnstart
@ %bb.0:
	ldr.w	r12, [r0, #24]
	cmp.w	r12, #3
	bhi	.LBB6_9
@ %bb.1:
.LCPI6_6:
	tbb	[pc, r12]
@ %bb.2:
.LJTI6_0:
	.byte	(.LBB6_3-(.LCPI6_6+4))/2
	.byte	(.LBB6_8-(.LCPI6_6+4))/2
	.byte	(.LBB6_5-(.LCPI6_6+4))/2
	.byte	(.LBB6_6-(.LCPI6_6+4))/2
	.p2align	1
.LBB6_3:
	vldr	s0, [r1]
	vldr	s2, [r0, #16]
	vadd.f32	s0, s0, s2
	vmov.f32	s2, #1.000000e+00
	vcmp.f32	s0, s2
	vmrs	APSR_nzcv, fpscr
	vstr	s0, [r0, #16]
	blt	.LBB6_9
@ %bb.4:
	mov.w	r3, #1065353216
	str	r3, [r0, #16]
	movs	r3, #1
	str	r3, [r0, #24]
	b	.LBB6_9
.LBB6_5:
	ldr	r3, [r1, #8]
	str	r3, [r0, #16]
	b	.LBB6_9
.LBB6_6:
	vldr	s0, [r1, #12]
	vldr	s2, [r0, #16]
	vldr	s4, .LCPI6_0
	vmul.f32	s0, s0, s2
	vcmp.f32	s0, s4
	vmrs	APSR_nzcv, fpscr
	vstr	s0, [r0, #16]
	bpl	.LBB6_9
@ %bb.7:
	vldr	s0, .LCPI6_1
	movs	r1, #0
	strb	r1, [r0]
	bx	lr
.LBB6_8:
	vldr	s0, [r1, #8]
	vldr	s2, [r0, #16]
	vldr	s4, [r1, #4]
	vsub.f32	s2, s2, s0
	vmul.f32	s2, s2, s4
	vadd.f32	s2, s2, s0
	vldr	s4, .LCPI6_2
	vsub.f32	s0, s2, s0
	vcmp.f32	s0, s4
	vmrs	APSR_nzcv, fpscr
	vstr	s2, [r0, #16]
	itt	mi
	movmi	r3, #2
	strmi	r3, [r0, #24]
.LBB6_9:
	ldrb	r1, [r1, #16]
	vldr	s0, [r0, #8]
	vldr	s2, [r0, #12]
	cmp	r1, #2
	beq	.LBB6_15
@ %bb.10:
	cmp	r1, #1
	beq	.LBB6_13
@ %bb.11:
	cmp	r1, #0
	bne	.LBB6_17
@ %bb.12:
	vldr	s4, .LCPI6_3
	vmul.f32	s4, s0, s4
	vcvt.s32.f32	s6, s4
	vmov	r1, s6
	add.w	r1, r2, r1, lsl #2
	addw	r1, r1, #1660
	vcvt.f32.s32	s8, s6
	vldr	s6, [r1]
	vldr	s10, [r1, #4]
	vsub.f32	s4, s4, s8
	vsub.f32	s8, s10, s6
	vmul.f32	s4, s8, s4
	vadd.f32	s4, s4, s6
	b	.LBB6_39
.LBB6_13:
	vmov.f32	s8, #5.000000e-01
	vmov.f32	s6, #-1.000000e+00
	vcmp.f32	s0, s8
	vmrs	APSR_nzcv, fpscr
	vmov.f32	s10, s6
	vcmp.f32	s0, s2
	vmov.f32	s4, #1.000000e+00
	it	mi
	vmovmi.f32	s10, s4
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_19
@ %bb.14:
	vdiv.f32	s12, s0, s2
	vadd.f32	s14, s12, s12
	vmul.f32	s12, s12, s12
	vsub.f32	s12, s14, s12
	vadd.f32	s12, s12, s6
	b	.LBB6_26
.LBB6_15:
	vadd.f32	s4, s0, s0
	vmov.f32	s6, #-1.000000e+00
	vcmp.f32	s0, s2
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s4, s4, s6
	bpl	.LBB6_21
@ %bb.16:
	vdiv.f32	s8, s0, s2
	vadd.f32	s10, s8, s8
	vmul.f32	s8, s8, s8
	vsub.f32	s8, s10, s8
	vadd.f32	s6, s8, s6
	vsub.f32	s4, s4, s6
	b	.LBB6_39
.LBB6_17:
	vmov.f32	s8, #5.000000e-01
	vmov.f32	s6, #-1.000000e+00
	vcmp.f32	s0, s8
	vmrs	APSR_nzcv, fpscr
	vmov.f32	s10, s6
	vcmp.f32	s0, s2
	vmov.f32	s4, #1.000000e+00
	it	mi
	vmovmi.f32	s10, s4
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_23
@ %bb.18:
	vdiv.f32	s12, s0, s2
	vadd.f32	s14, s12, s12
	vmul.f32	s12, s12, s12
	vsub.f32	s12, s14, s12
	vadd.f32	s12, s12, s6
	b	.LBB6_33
.LBB6_19:
	vsub.f32	s12, s4, s2
	vcmp.f32	s12, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_25
@ %bb.20:
	vadd.f32	s12, s0, s6
	vdiv.f32	s12, s12, s2
	vmul.f32	s14, s12, s12
	vadd.f32	s14, s14, s12
	vadd.f32	s12, s12, s14
	vadd.f32	s12, s12, s4
	b	.LBB6_26
.LBB6_21:
	vmov.f32	s8, #1.000000e+00
	vsub.f32	s10, s8, s2
	vcmp.f32	s10, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_31
@ %bb.22:
	vadd.f32	s6, s0, s6
	vdiv.f32	s6, s6, s2
	vmul.f32	s10, s6, s6
	vadd.f32	s10, s10, s6
	vadd.f32	s6, s6, s10
	vadd.f32	s6, s6, s8
	vsub.f32	s4, s4, s6
	b	.LBB6_39
.LBB6_23:
	vsub.f32	s12, s4, s2
	vcmp.f32	s12, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_32
@ %bb.24:
	vadd.f32	s12, s0, s6
	vdiv.f32	s12, s12, s2
	vmul.f32	s14, s12, s12
	vadd.f32	s14, s14, s12
	vadd.f32	s12, s12, s14
	vadd.f32	s12, s12, s4
	b	.LBB6_33
.LBB6_25:
	vldr	s12, .LCPI6_1
.LBB6_26:
	vmov.f32	s14, #-5.000000e-01
	vcmp.f32	s0, s8
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s14, s8
	vadd.f32	s14, s0, s14
	vcmp.f32	s14, s2
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s8, s10, s12
	bpl	.LBB6_28
@ %bb.27:
	vdiv.f32	s4, s14, s2
	vadd.f32	s10, s4, s4
	vmul.f32	s4, s4, s4
	vsub.f32	s4, s10, s4
	vadd.f32	s4, s4, s6
	vsub.f32	s4, s8, s4
	b	.LBB6_39
.LBB6_28:
	vsub.f32	s10, s4, s2
	vcmp.f32	s10, s14
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_30
@ %bb.29:
	vadd.f32	s6, s14, s6
	vdiv.f32	s6, s6, s2
	vmul.f32	s10, s6, s6
	vadd.f32	s10, s10, s6
	vadd.f32	s6, s6, s10
	vadd.f32	s4, s6, s4
	vsub.f32	s4, s8, s4
	b	.LBB6_39
.LBB6_30:
	vldr	s4, .LCPI6_1
	vsub.f32	s4, s8, s4
	b	.LBB6_39
.LBB6_31:
	vldr	s6, .LCPI6_1
	vsub.f32	s4, s4, s6
	b	.LBB6_39
.LBB6_32:
	vldr	s12, .LCPI6_1
.LBB6_33:
	vmov.f32	s14, #-5.000000e-01
	vcmp.f32	s0, s8
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s14, s8
	vadd.f32	s14, s0, s14
	vcmp.f32	s14, s2
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s8, s10, s12
	bpl	.LBB6_35
@ %bb.34:
	vdiv.f32	s4, s14, s2
	vadd.f32	s10, s4, s4
	vmul.f32	s4, s4, s4
	vsub.f32	s4, s10, s4
	vadd.f32	s4, s4, s6
	b	.LBB6_38
.LBB6_35:
	vsub.f32	s10, s4, s2
	vcmp.f32	s10, s14
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB6_37
@ %bb.36:
	vadd.f32	s6, s14, s6
	vdiv.f32	s6, s6, s2
	vmul.f32	s10, s6, s6
	vadd.f32	s10, s10, s6
	vadd.f32	s6, s6, s10
	vadd.f32	s4, s6, s4
	b	.LBB6_38
.LBB6_37:
	vldr	s4, .LCPI6_1
.LBB6_38:
	vsub.f32	s4, s8, s4
	vmov.f32	s8, #4.000000e+00
	vldr	s6, [r0, #20]
	vmul.f32	s4, s4, s8
	vmul.f32	s4, s4, s2
	vldr	s8, .LCPI6_4
	vadd.f32	s4, s4, s6
	vmul.f32	s4, s4, s8
	vstr	s4, [r0, #20]
.LBB6_39:
	vadd.f32	s0, s0, s2
	vmov.f32	s2, #-1.000000e+00
	vmov.f32	s6, #1.000000e+00
	vadd.f32	s2, s0, s2
	vcmp.f32	s0, s6
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s2, s0
	vldr	s0, [r0, #16]
	vstr	s2, [r0, #8]
	vldr	s2, .LCPI6_5
	vmul.f32	s0, s4, s0
	vmul.f32	s0, s0, s2
	bx	lr
	.p2align	2
@ %bb.40:
.LCPI6_0:
	.long	0x3a03126f                      @ float 5.00000024E-4
.LCPI6_1:
	.long	0x00000000                      @ float 0
.LCPI6_2:
	.long	0x3a83126f                      @ float 0.00100000005
.LCPI6_3:
	.long	0x43800000                      @ float 256
.LCPI6_4:
	.long	0x3f7fbe77                      @ float 0.999000012
.LCPI6_5:
	.long	0x3ee66666                      @ float 0.449999988
.Lfunc_end6:
	.size	synth_sample, .Lfunc_end6-synth_sample
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_square                        @ -- Begin function m_square
	.p2align	2
	.type	m_square,%function
	.code	16                              @ @m_square
	.thumb_func
m_square:
	.fnstart
@ %bb.0:
	vldr	s0, [r0, #8]
	vldr	s2, [r0, #12]
	movs	r1, #2
	vcmp.f32	s0, s2
	str	r1, [r0, #24]
	movs	r1, #0
	vmrs	APSR_nzcv, fpscr
	str	r1, [r0, #16]
	bpl	.LBB7_2
@ %bb.1:
	vdiv.f32	s4, s0, s2
	vadd.f32	s6, s4, s4
	vmul.f32	s4, s4, s4
	vsub.f32	s4, s6, s4
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s4, s4, s6
	b	.LBB7_5
.LBB7_2:
	vmov.f32	s4, #1.000000e+00
	vsub.f32	s6, s4, s2
	vcmp.f32	s6, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB7_4
@ %bb.3:
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s6, s0, s6
	vdiv.f32	s6, s6, s2
	vmul.f32	s8, s6, s6
	vadd.f32	s8, s8, s6
	vadd.f32	s6, s6, s8
	vadd.f32	s4, s6, s4
	b	.LBB7_5
.LBB7_4:
	vldr	s4, .LCPI7_0
.LBB7_5:
	vmov.f32	s6, #5.000000e-01
	vmov.f32	s8, #-5.000000e-01
	vcmp.f32	s0, s6
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s8, s6
	vadd.f32	s8, s0, s8
	vcmp.f32	s8, s2
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB7_7
@ %bb.6:
	vdiv.f32	s8, s8, s2
	vadd.f32	s10, s8, s8
	vmul.f32	s8, s8, s8
	vsub.f32	s8, s10, s8
	vmov.f32	s10, #-1.000000e+00
	b	.LBB7_9
.LBB7_7:
	vmov.f32	s10, #1.000000e+00
	vsub.f32	s12, s10, s2
	vcmp.f32	s12, s8
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB7_10
@ %bb.8:
	vmov.f32	s12, #-1.000000e+00
	vadd.f32	s8, s8, s12
	vdiv.f32	s8, s8, s2
	vmul.f32	s12, s8, s8
	vadd.f32	s12, s12, s8
	vadd.f32	s8, s8, s12
.LBB7_9:
	vadd.f32	s8, s8, s10
	b	.LBB7_11
.LBB7_10:
	vldr	s8, .LCPI7_0
.LBB7_11:
	vmov.f32	s10, #1.000000e+00
	vmov.f32	s12, #-1.000000e+00
	vcmp.f32	s0, s6
	vadd.f32	s0, s0, s2
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s2, s0, s12
	vcmp.f32	s0, s10
	it	mi
	vmovmi.f32	s12, s10
	vadd.f32	s4, s12, s4
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s2, s0
	vldr	s0, .LCPI7_0
	vsub.f32	s4, s4, s8
	vldr	s6, .LCPI7_1
	vmul.f32	s0, s4, s0
	vmul.f32	s0, s0, s6
	vstr	s2, [r0, #8]
	bx	lr
	.p2align	2
@ %bb.12:
.LCPI7_0:
	.long	0x00000000                      @ float 0
.LCPI7_1:
	.long	0x3ee66666                      @ float 0.449999988
.Lfunc_end7:
	.size	m_square, .Lfunc_end7-m_square
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_saw                           @ -- Begin function m_saw
	.p2align	2
	.type	m_saw,%function
	.code	16                              @ @m_saw
	.thumb_func
m_saw:
	.fnstart
@ %bb.0:
	vldr	s0, [r0, #8]
	vldr	s2, [r0, #12]
	movs	r1, #2
	vcmp.f32	s0, s2
	str	r1, [r0, #24]
	movs	r1, #0
	vmrs	APSR_nzcv, fpscr
	str	r1, [r0, #16]
	bpl	.LBB8_2
@ %bb.1:
	vdiv.f32	s4, s0, s2
	vadd.f32	s6, s4, s4
	vmul.f32	s4, s4, s4
	vsub.f32	s4, s6, s4
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s4, s4, s6
	b	.LBB8_5
.LBB8_2:
	vmov.f32	s4, #1.000000e+00
	vsub.f32	s6, s4, s2
	vcmp.f32	s6, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB8_4
@ %bb.3:
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s6, s0, s6
	vdiv.f32	s6, s6, s2
	vmul.f32	s8, s6, s6
	vadd.f32	s8, s8, s6
	vadd.f32	s6, s6, s8
	vadd.f32	s4, s6, s4
	b	.LBB8_5
.LBB8_4:
	vldr	s4, .LCPI8_0
.LBB8_5:
	vadd.f32	s6, s0, s0
	vmov.f32	s8, #-1.000000e+00
	vadd.f32	s6, s6, s8
	vsub.f32	s4, s6, s4
	vadd.f32	s0, s0, s2
	vmov.f32	s6, #1.000000e+00
	vadd.f32	s2, s0, s8
	vcmp.f32	s0, s6
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s2, s0
	vldr	s0, .LCPI8_0
	vldr	s6, .LCPI8_1
	vmul.f32	s0, s4, s0
	vmul.f32	s0, s0, s6
	vstr	s2, [r0, #8]
	bx	lr
	.p2align	2
@ %bb.6:
.LCPI8_0:
	.long	0x00000000                      @ float 0
.LCPI8_1:
	.long	0x3ee66666                      @ float 0.449999988
.Lfunc_end8:
	.size	m_saw, .Lfunc_end8-m_saw
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_tri                           @ -- Begin function m_tri
	.p2align	2
	.type	m_tri,%function
	.code	16                              @ @m_tri
	.thumb_func
m_tri:
	.fnstart
@ %bb.0:
	vldr	s2, [r0, #8]
	vldr	s0, [r0, #12]
	movs	r1, #2
	vcmp.f32	s2, s0
	str	r1, [r0, #24]
	movs	r1, #0
	vmrs	APSR_nzcv, fpscr
	str	r1, [r0, #16]
	bpl	.LBB9_2
@ %bb.1:
	vdiv.f32	s4, s2, s0
	vadd.f32	s6, s4, s4
	vmul.f32	s4, s4, s4
	vsub.f32	s4, s6, s4
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s4, s4, s6
	b	.LBB9_5
.LBB9_2:
	vmov.f32	s4, #1.000000e+00
	vsub.f32	s6, s4, s0
	vcmp.f32	s6, s2
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB9_4
@ %bb.3:
	vmov.f32	s6, #-1.000000e+00
	vadd.f32	s6, s2, s6
	vdiv.f32	s6, s6, s0
	vmul.f32	s8, s6, s6
	vadd.f32	s8, s8, s6
	vadd.f32	s6, s6, s8
	vadd.f32	s4, s6, s4
	b	.LBB9_5
.LBB9_4:
	vldr	s4, .LCPI9_0
.LBB9_5:
	vmov.f32	s6, #5.000000e-01
	vmov.f32	s8, #-5.000000e-01
	vcmp.f32	s2, s6
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s8, s6
	vadd.f32	s8, s2, s8
	vcmp.f32	s8, s0
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB9_7
@ %bb.6:
	vdiv.f32	s8, s8, s0
	vadd.f32	s10, s8, s8
	vmul.f32	s8, s8, s8
	vsub.f32	s8, s10, s8
	vmov.f32	s10, #-1.000000e+00
	b	.LBB9_9
.LBB9_7:
	vmov.f32	s10, #1.000000e+00
	vsub.f32	s12, s10, s0
	vcmp.f32	s12, s8
	vmrs	APSR_nzcv, fpscr
	bpl	.LBB9_10
@ %bb.8:
	vmov.f32	s12, #-1.000000e+00
	vadd.f32	s8, s8, s12
	vdiv.f32	s8, s8, s0
	vmul.f32	s12, s8, s8
	vadd.f32	s12, s12, s8
	vadd.f32	s8, s8, s12
.LBB9_9:
	vadd.f32	s8, s8, s10
	b	.LBB9_11
.LBB9_10:
	vldr	s8, .LCPI9_0
.LBB9_11:
	vmov.f32	s12, #-1.000000e+00
	vcmp.f32	s2, s6
	vadd.f32	s2, s2, s0
	vmov.f32	s10, #1.000000e+00
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s6, s2, s12
	it	mi
	vmovmi.f32	s12, s10
	vadd.f32	s4, s12, s4
	vsub.f32	s4, s4, s8
	vmov.f32	s12, #4.000000e+00
	vldr	s8, [r0, #20]
	vmul.f32	s4, s4, s12
	vmul.f32	s0, s4, s0
	vldr	s4, .LCPI9_1
	vadd.f32	s0, s0, s8
	vmul.f32	s0, s0, s4
	vcmp.f32	s2, s10
	vstr	s0, [r0, #20]
	vmrs	APSR_nzcv, fpscr
	it	lt
	vmovlt.f32	s6, s2
	vldr	s2, .LCPI9_0
	vldr	s4, .LCPI9_2
	vmul.f32	s0, s0, s2
	vmul.f32	s0, s0, s4
	vstr	s6, [r0, #8]
	bx	lr
	.p2align	2
@ %bb.12:
.LCPI9_0:
	.long	0x00000000                      @ float 0
.LCPI9_1:
	.long	0x3f7fbe77                      @ float 0.999000012
.LCPI9_2:
	.long	0x3ee66666                      @ float 0.449999988
.Lfunc_end9:
	.size	m_tri, .Lfunc_end9-m_tri
	.cantunwind
	.fnend
                                        @ -- End function
	.globl	m_block                         @ -- Begin function m_block
	.p2align	2
	.type	m_block,%function
	.code	16                              @ @m_block
	.thumb_func
m_block:
	.fnstart
@ %bb.0:
	.save	{r4, r5, r6, r7, lr}
	push	{r4, r5, r6, r7, lr}
	.setfp	r7, sp, #12
	add	r7, sp, #12
	.save	{r8, r9, r10, r11}
	push.w	{r8, r9, r10, r11}
	.pad	#4
	sub	sp, #4
	.vsave	{d8, d9, d10, d11, d12, d13, d14, d15}
	vpush	{d8, d9, d10, d11, d12, d13, d14, d15}
	.pad	#48
	sub	sp, #48
	ldr	r5, [r0]
	mov	r4, r0
	ldrb	r0, [r5, #2]
	vldr	s18, .LCPI10_21
	vmov	s0, r0
	ldrb	r0, [r5, #4]
	vcvt.f32.u32	s0, s0
	vdiv.f32	s0, s0, s18
	vmov	s2, r0
	vcvt.f32.u32	s2, s2
	vdiv.f32	s2, s2, s18
	ldrb	r0, [r5, #3]
	vldr	s6, .LCPI10_22
	vmov	s4, r0
	vcvt.f32.u32	s4, s4
	vdiv.f32	s24, s4, s18
	vmov.f32	s4, #1.500000e+00
	vldr	s22, .LCPI10_23
	vmov.f32	s20, #1.000000e+00
	vmov.f32	s26, #2.500000e-01
	vmov.f32	s28, #-1.000000e+00
	vmul.f32	s0, s0, s0
	vmul.f32	s0, s0, s4
	vadd.f32	s0, s0, s6
	vmul.f32	s2, s2, s2
	vldr	s6, .LCPI10_24
	vmul.f32	s2, s2, s4
	vadd.f32	s2, s2, s6
	vmul.f32	s0, s0, s22
	vmul.f32	s2, s2, s22
	vdiv.f32	s0, s20, s0
	vmul.f32	s2, s2, s26
	vdiv.f32	s1, s28, s2
	vldr	s16, .LCPI10_25
	str	r1, [sp, #20]                   @ 4-byte Spill
	addw	r11, r4, #1636
	vstr	s0, [sp, #28]
	vmov.f32	s0, s16
	bl	powf
	vstr	s0, [sp, #32]
	vmul.f32	s0, s24, s24
	vmov.f32	s2, #2.500000e+00
	vmul.f32	s0, s0, s2
	vldr	s2, .LCPI10_26
	ldrb	r0, [r5, #5]
	vadd.f32	s0, s0, s2
	vmov	s2, r0
	vmul.f32	s0, s0, s22
	vcvt.f32.u32	s2, s2
	vmul.f32	s0, s0, s26
	vdiv.f32	s2, s2, s18
	vdiv.f32	s1, s28, s0
	vmov.f32	s0, s16
	vstr	s2, [sp, #36]
	bl	powf
	vstr	s0, [sp, #40]
	ldrb	r0, [r5, #7]
	vldr	s2, .LCPI10_27
	strb.w	r0, [sp, #44]
	ldrb	r0, [r5]
	vmov	s0, r0
	vcvt.f32.u32	s0, s0
	vdiv.f32	s0, s0, s18
	vmul.f32	s1, s0, s2
	vmov.f32	s0, #2.000000e+00
	bl	powf
	vldr	s2, .LCPI10_28
	vldr	s6, .LCPI10_29
	vmul.f32	s0, s0, s2
	vcmp.f32	s0, s6
	vldr	s4, .LCPI10_30
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s0, s6
	vmul.f32	s0, s0, s4
	vdiv.f32	s12, s0, s22
	ldrb	r0, [r5, #1]
	vldr	s6, .LCPI10_31
	vmov	s0, r0
	vcvt.f32.u32	s0, s0
	vdiv.f32	s0, s0, s18
	vmov.f32	s16, #9.000000e+00
	vldr	s10, .LCPI10_32
	vldr	s1, .LCPI10_33
	vldr	s7, .LCPI10_34
	vldr	s9, .LCPI10_35
	vdiv.f32	s8, s12, s6
	vmul.f32	s2, s0, s16
	vadd.f32	s2, s2, s9
	vdiv.f32	s2, s20, s2
	vcvt.s32.f32	s0, s8
	vcvt.f32.s32	s0, s0
	vmul.f32	s0, s0, s10
	vadd.f32	s0, s0, s12
	vadd.f32	s12, s12, s1
	vdiv.f32	s3, s12, s6
	vadd.f32	s8, s0, s10
	vcmp.f32	s0, s4
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s0, s8
	vldr	s8, .LCPI10_36
	vadd.f32	s14, s0, s6
	vcmp.f32	s0, s8
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s0, s14
	vsub.f32	s14, s4, s0
	vcmp.f32	s0, s1
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s0, s14
	vcvt.s32.f32	s3, s3
	vldr	s14, .LCPI10_37
	vcvt.f32.s32	s3, s3
	vmul.f32	s3, s3, s10
	vcmp.f32	s0, s14
	vadd.f32	s12, s3, s12
	vsub.f32	s5, s8, s0
	vmrs	APSR_nzcv, fpscr
	vadd.f32	s10, s12, s10
	vcmp.f32	s12, s4
	it	mi
	vmovmi.f32	s0, s5
	vmul.f32	s5, s0, s0
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s12, s10
	vldr	s10, .LCPI10_38
	vdiv.f32	s3, s5, s7
	vadd.f32	s6, s12, s6
	vcmp.f32	s12, s8
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s12, s6
	vdiv.f32	s6, s5, s10
	vcmp.f32	s12, s1
	vmov.f32	s1, #-2.000000e+01
	vsub.f32	s4, s4, s12
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s12, s4
	vdiv.f32	s4, s5, s1
	vcmp.f32	s12, s14
	vmov.f32	s14, #-6.000000e+00
	vdiv.f32	s5, s5, s14
	vsub.f32	s8, s8, s12
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s12, s8
	vmul.f32	s8, s12, s12
	vdiv.f32	s7, s8, s7
	vdiv.f32	s10, s8, s10
	vdiv.f32	s1, s8, s1
	vdiv.f32	s8, s8, s14
	vsub.f32	s14, s20, s3
	vmul.f32	s6, s6, s14
	vadd.f32	s6, s6, s20
	vmul.f32	s4, s4, s6
	vadd.f32	s4, s4, s20
	vmul.f32	s4, s5, s4
	vadd.f32	s4, s4, s20
	vmul.f32	s0, s0, s4
	vsub.f32	s4, s20, s7
	vmul.f32	s4, s10, s4
	vadd.f32	s4, s4, s20
	vmul.f32	s4, s1, s4
	vadd.f32	s4, s4, s20
	vmul.f32	s4, s8, s4
	vadd.f32	s4, s4, s20
	vmul.f32	s4, s12, s4
	vdiv.f32	s0, s0, s4
	vadd.f32	s2, s2, s0
	vmul.f32	s2, s0, s2
	vadd.f32	s2, s2, s20
	vdiv.f32	s2, s20, s2
	vstr	s2, [r11, #8]
	vmul.f32	s2, s0, s2
	vmul.f32	s0, s0, s2
	vstr	s2, [r11, #12]
	vstr	s0, [r11, #16]
	ldrb	r0, [r5, #6]
	vldr	s2, .LCPI10_18
	vmov	s0, r0
	vcvt.f32.u32	s0, s0
	vdiv.f32	s0, s0, s18
	ldrb.w	r0, [r4, #2688]
	cbz	r0, .LBB10_2
@ %bb.1:
	ldrb	r0, [r5, #8]
	movw	r1, #37767
	cmp	r0, #60
	it	ls
	movls	r0, #60
	cmp	r0, #240
	it	hs
	movhs	r0, #240
	movt	r1, #3
	udiv	r0, r1, r0
	str.w	r0, [r4, #2696]
.LBB10_2:
	addw	r0, r4, #1140
	str	r0, [sp, #16]                   @ 4-byte Spill
	add.w	r0, r4, #1216
	str	r0, [sp, #12]                   @ 4-byte Spill
	addw	r0, r4, #1292
	str	r0, [sp, #8]                    @ 4-byte Spill
	add.w	r0, r4, #1368
	vldr	s22, .LCPI10_19
	vldr	s30, .LCPI10_20
	vmul.f32	s20, s0, s2
	add.w	r9, r4, #1520
	addw	r10, r4, #1548
	add.w	r6, r4, #1576
	addw	r5, r4, #1604
	add.w	r2, r4, #1064
	str	r0, [sp, #4]                    @ 4-byte Spill
	addw	r0, r4, #1444
	vmov.f32	s24, #3.000000e+00
	vmov.f32	s26, #-3.000000e+00
	vmov.f32	s28, #2.700000e+01
	mov.w	r8, #0
	str	r0, [sp]                        @ 4-byte Spill
	str	r2, [sp, #24]                   @ 4-byte Spill
	b	.LBB10_19
	.p2align	2
@ %bb.3:
.LCPI10_21:
	.long	0x42fe0000                      @ float 127
	.p2align	2
@ %bb.4:
.LCPI10_22:
	.long	0x3b449ba6                      @ float 0.00300000003
	.p2align	2
@ %bb.5:
.LCPI10_23:
	.long	0x46742400                      @ float 15625
	.p2align	2
@ %bb.6:
.LCPI10_24:
	.long	0x3d4ccccd                      @ float 0.0500000007
	.p2align	2
@ %bb.7:
.LCPI10_25:
	.long	0x402df854                      @ float 2.71828175
	.p2align	2
@ %bb.8:
.LCPI10_26:
	.long	0x3ca3d70a                      @ float 0.0199999996
	.p2align	2
@ %bb.9:
.LCPI10_27:
	.long	0x40eccccd                      @ float 7.4000001
	.p2align	2
@ %bb.10:
.LCPI10_28:
	.long	0x42700000                      @ float 60
	.p2align	2
@ %bb.11:
.LCPI10_29:
	.long	0x45cd1400                      @ float 6562.5
	.p2align	2
@ %bb.12:
.LCPI10_30:
	.long	0x40490fdb                      @ float 3.14159274
	.p2align	2
@ %bb.13:
.LCPI10_31:
	.long	0x40c90fdb                      @ float 6.28318548
	.p2align	2
@ %bb.14:
.LCPI10_32:
	.long	0xc0c90fdb                      @ float -6.28318548
	.p2align	2
@ %bb.15:
.LCPI10_33:
	.long	0x3fc90fdb                      @ float 1.57079637
	.p2align	2
@ %bb.16:
.LCPI10_34:
	.long	0x42900000                      @ float 72
	.p2align	2
@ %bb.17:
.LCPI10_35:
	.long	0x3f19999a                      @ float 0.600000024
	.p2align	2
.LBB10_18:                              @   in Loop: Header=BB10_19 Depth=1
	vldr	s0, [r11, #4]
	vldr	s4, [r11]
	vldr	s6, [r11, #12]
	vldr	s8, [r11, #16]
	vsub.f32	s2, s17, s0
	vmul.f32	s10, s6, s4
	vadd.f32	s10, s10, s0
	vmul.f32	s8, s8, s2
	vadd.f32	s8, s8, s10
	vmul.f32	s10, s20, s8
	vcmp.f32	s10, s24
	ldr	r2, [sp, #24]                   @ 4-byte Reload
	vmrs	APSR_nzcv, fpscr
	it	gt
	vmovgt.f32	s10, s24
	vcmp.f32	s10, s26
	vmrs	APSR_nzcv, fpscr
	it	mi
	vmovmi.f32	s10, s26
	vmul.f32	s12, s10, s10
	vadd.f32	s12, s12, s28
	vmul.f32	s14, s10, s16
	vmul.f32	s12, s10, s12
	vmul.f32	s10, s14, s10
	vadd.f32	s10, s10, s28
	vdiv.f32	s10, s12, s10
	vldr	s12, [r11, #8]
	vmul.f32	s2, s2, s6
	vmul.f32	s6, s12, s4
	vadd.f32	s2, s6, s2
	vadd.f32	s2, s2, s2
	vsub.f32	s2, s2, s4
	vadd.f32	s4, s8, s8
	vsub.f32	s0, s4, s0
	vstr	s0, [r11, #4]
	ldr	r1, [sp, #20]                   @ 4-byte Reload
	vstr	s2, [r11]
	vmul.f32	s0, s10, s18
	vadd.f32	s0, s0, s30
	vcvt.s32.f32	s0, s0
	vmov	r0, s0
	strb.w	r0, [r1, r8]
	add.w	r8, r8, #1
	cmp.w	r8, #64
	beq.w	.LBB10_63
.LBB10_19:                              @ =>This Inner Loop Header: Depth=1
	ldrb.w	r0, [r4, #2688]
	cbz	r0, .LBB10_24
@ %bb.20:                               @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r0, [r4, #2692]
	cbnz	r0, .LBB10_22
@ %bb.21:                               @   in Loop: Header=BB10_19 Depth=1
	ldrsb.w	r0, [r4, #2689]
	adds	r0, #1
	uxth	r1, r0
	add.w	r1, r0, r1, lsr #12
	and	r1, r1, #240
	subs	r0, r0, r1
	strb.w	r0, [r4, #2689]
	mov	r0, r4
	bl	seq_do_step
	ldr	r2, [sp, #24]                   @ 4-byte Reload
	ldr.w	r0, [r4, #2696]
	str.w	r0, [r4, #2692]
.LBB10_22:                              @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r1, [r4, #2692]
	ldr.w	r0, [r4, #2700]
	subs	r1, #1
	str.w	r1, [r4, #2692]
	cbz	r0, .LBB10_24
@ %bb.23:                               @   in Loop: Header=BB10_19 Depth=1
	subs	r0, #1
	str.w	r0, [r4, #2700]
	beq	.LBB10_47
.LBB10_24:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb	r0, [r2]
	vmov.f32	s17, s22
	cbz	r0, .LBB10_26
@ %bb.25:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	mov	r1, r2
	bl	drum_sample
	vadd.f32	s17, s0, s22
.LBB10_26:                              @   in Loop: Header=BB10_19 Depth=1
	ldr	r1, [sp, #16]                   @ 4-byte Reload
	ldrb	r0, [r1]
	cbz	r0, .LBB10_28
@ %bb.27:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	bl	drum_sample
	vadd.f32	s17, s17, s0
.LBB10_28:                              @   in Loop: Header=BB10_19 Depth=1
	ldr	r1, [sp, #12]                   @ 4-byte Reload
	ldrb	r0, [r1]
	cbz	r0, .LBB10_30
@ %bb.29:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	bl	drum_sample
	vadd.f32	s17, s17, s0
.LBB10_30:                              @   in Loop: Header=BB10_19 Depth=1
	ldr	r1, [sp, #8]                    @ 4-byte Reload
	ldrb	r0, [r1]
	cbz	r0, .LBB10_32
@ %bb.31:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	bl	drum_sample
	vadd.f32	s17, s17, s0
.LBB10_32:                              @   in Loop: Header=BB10_19 Depth=1
	ldr	r1, [sp, #4]                    @ 4-byte Reload
	ldrb	r0, [r1]
	cbz	r0, .LBB10_34
@ %bb.33:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	bl	drum_sample
	vadd.f32	s17, s17, s0
.LBB10_34:                              @   in Loop: Header=BB10_19 Depth=1
	ldr	r1, [sp]                        @ 4-byte Reload
	ldrb	r0, [r1]
	cbz	r0, .LBB10_36
@ %bb.35:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r4
	bl	drum_sample
	vadd.f32	s17, s17, s0
.LBB10_36:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r9]
	cbz	r0, .LBB10_38
@ %bb.37:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r9
	add	r1, sp, #28
	mov	r2, r4
	bl	synth_sample
	vadd.f32	s17, s17, s0
.LBB10_38:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r10]
	cbz	r0, .LBB10_40
@ %bb.39:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r10
	add	r1, sp, #28
	mov	r2, r4
	bl	synth_sample
	vadd.f32	s17, s17, s0
.LBB10_40:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb	r0, [r6]
	cbz	r0, .LBB10_42
@ %bb.41:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r6
	add	r1, sp, #28
	mov	r2, r4
	bl	synth_sample
	vadd.f32	s17, s17, s0
.LBB10_42:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb	r0, [r5]
	cmp	r0, #0
	beq.w	.LBB10_18
@ %bb.43:                               @   in Loop: Header=BB10_19 Depth=1
	mov	r0, r5
	add	r1, sp, #28
	mov	r2, r4
	bl	synth_sample
	vadd.f32	s17, s17, s0
	b	.LBB10_18
	.p2align	2
@ %bb.44:
.LCPI10_36:
	.long	0xc0490fdb                      @ float -3.14159274
	.p2align	2
@ %bb.45:
.LCPI10_37:
	.long	0xbfc90fdb                      @ float -1.57079637
	.p2align	2
@ %bb.46:
.LCPI10_38:
	.long	0xc2280000                      @ float -42
	.p2align	1
.LBB10_47:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r9]
	cbz	r0, .LBB10_51
@ %bb.48:                               @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r4, #1521]
	cmp	r0, #2
	bne	.LBB10_51
@ %bb.49:                               @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r0, [r4, #1544]
	cmp	r0, #3
	beq	.LBB10_51
@ %bb.50:                               @   in Loop: Header=BB10_19 Depth=1
	movs	r0, #3
	str.w	r0, [r4, #1544]
	movs	r0, #0
	strb.w	r0, [r4, #1521]
.LBB10_51:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r10]
	cbz	r0, .LBB10_55
@ %bb.52:                               @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r4, #1549]
	cmp	r0, #2
	bne	.LBB10_55
@ %bb.53:                               @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r0, [r4, #1572]
	cmp	r0, #3
	beq	.LBB10_55
@ %bb.54:                               @   in Loop: Header=BB10_19 Depth=1
	movs	r0, #3
	str.w	r0, [r4, #1572]
	movs	r0, #0
	strb.w	r0, [r4, #1549]
.LBB10_55:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb	r0, [r6]
	cbz	r0, .LBB10_59
@ %bb.56:                               @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r4, #1577]
	cmp	r0, #2
	bne	.LBB10_59
@ %bb.57:                               @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r0, [r4, #1600]
	cmp	r0, #3
	beq	.LBB10_59
@ %bb.58:                               @   in Loop: Header=BB10_19 Depth=1
	movs	r0, #3
	str.w	r0, [r4, #1600]
	movs	r0, #0
	strb.w	r0, [r4, #1577]
.LBB10_59:                              @   in Loop: Header=BB10_19 Depth=1
	ldrb	r0, [r5]
	cmp	r0, #0
	beq.w	.LBB10_24
@ %bb.60:                               @   in Loop: Header=BB10_19 Depth=1
	ldrb.w	r0, [r4, #1605]
	cmp	r0, #2
	bne.w	.LBB10_24
@ %bb.61:                               @   in Loop: Header=BB10_19 Depth=1
	ldr.w	r0, [r4, #1628]
	cmp	r0, #3
	beq.w	.LBB10_24
@ %bb.62:                               @   in Loop: Header=BB10_19 Depth=1
	movs	r0, #3
	str.w	r0, [r4, #1628]
	movs	r0, #0
	strb.w	r0, [r4, #1605]
	b	.LBB10_24
.LBB10_63:
	add	sp, #48
	vpop	{d8, d9, d10, d11, d12, d13, d14, d15}
	add	sp, #4
	pop.w	{r8, r9, r10, r11}
	pop	{r4, r5, r6, r7, pc}
	.p2align	2
@ %bb.64:
.LCPI10_18:
	.long	0x3f666666                      @ float 0.899999976
.LCPI10_19:
	.long	0x00000000                      @ float 0
.LCPI10_20:
	.long	0x43000000                      @ float 128
.Lfunc_end10:
	.size	m_block, .Lfunc_end10-m_block
	.cantunwind
	.fnend
                                        @ -- End function
	.p2align	2                               @ -- Begin function seq_do_step
	.type	seq_do_step,%function
	.code	16                              @ @seq_do_step
	.thumb_func
seq_do_step:
	.fnstart
@ %bb.0:
	.save	{r4, r5, r6, r7, lr}
	push	{r4, r5, r6, r7, lr}
	.setfp	r7, sp, #12
	add	r7, sp, #12
	.save	{r8, r9, r10, r11}
	push.w	{r8, r9, r10, r11}
	.pad	#4
	sub	sp, #4
	.vsave	{d8, d9, d10, d11, d12, d13, d14, d15}
	vpush	{d8, d9, d10, d11, d12, d13, d14, d15}
	.pad	#24
	sub	sp, #24
	mov	r4, r0
	ldrsb.w	r0, [r0, #2689]
	vldr	s22, .LCPI11_17
	str	r0, [sp, #20]                   @ 4-byte Spill
	addw	r0, r4, #1140
	str	r0, [sp, #16]                   @ 4-byte Spill
	add.w	r0, r4, #1216
	str	r0, [sp, #12]                   @ 4-byte Spill
	addw	r0, r4, #1292
	str	r0, [sp, #8]                    @ 4-byte Spill
	add.w	r0, r4, #1368
	vldr	s24, .LCPI11_18
	vldr	s26, .LCPI11_19
	vldr	s20, .LCPI11_20
	vldr	s30, .LCPI11_21
	vldr	s16, .LCPI11_22
	vldr	s18, .LCPI11_23
	vldr	s19, .LCPI11_24
	vldr	s21, .LCPI11_25
	vldr	s23, .LCPI11_26
	vldr	s27, .LCPI11_27
	vldr	s29, .LCPI11_28
	vldr	s31, .LCPI11_29
	add.w	r6, r4, #1064
	str	r0, [sp, #4]                    @ 4-byte Spill
	addw	r0, r4, #1444
	mov.w	r11, #1065353216
	vmov.f32	s17, #-1.000000e+00
	vmov.f32	s25, #2.500000e-01
	mov.w	r10, #0
	str	r0, [sp]                        @ 4-byte Spill
	b	.LBB11_3
.LBB11_1:                               @   in Loop: Header=BB11_3 Depth=1
	str	r0, [r5, #68]
	str	r0, [r5, #72]
.LBB11_2:                               @   in Loop: Header=BB11_3 Depth=1
	add.w	r10, r10, #4
	cmp.w	r10, #16
	beq.w	.LBB11_19
.LBB11_3:                               @ =>This Inner Loop Header: Depth=1
	ldr	r0, [r4, #4]
	ldr	r1, [sp, #20]                   @ 4-byte Reload
	add	r0, r1
	ldrb.w	r0, [r0, r10, lsl #2]
	cmp	r0, #0
	beq	.LBB11_2
@ %bb.4:                                @   in Loop: Header=BB11_3 Depth=1
	movw	r1, :lower16:seq_do_step.map
	ldrb	r0, [r6]
	movt	r1, :upper16:seq_do_step.map
	ldr.w	r9, [r1, r10]
	mov	r5, r6
	cbz	r0, .LBB11_11
@ %bb.5:                                @   in Loop: Header=BB11_3 Depth=1
	ldr	r5, [sp, #16]                   @ 4-byte Reload
	ldrb	r0, [r5]
	cbz	r0, .LBB11_11
@ %bb.6:                                @   in Loop: Header=BB11_3 Depth=1
	ldr	r5, [sp, #12]                   @ 4-byte Reload
	ldrb	r0, [r5]
	cbz	r0, .LBB11_11
@ %bb.7:                                @   in Loop: Header=BB11_3 Depth=1
	ldr	r5, [sp, #8]                    @ 4-byte Reload
	ldrb	r0, [r5]
	cbz	r0, .LBB11_11
@ %bb.8:                                @   in Loop: Header=BB11_3 Depth=1
	ldr	r5, [sp, #4]                    @ 4-byte Reload
	ldrb	r0, [r5]
	cbz	r0, .LBB11_11
@ %bb.9:                                @   in Loop: Header=BB11_3 Depth=1
	ldr	r5, [sp]                        @ 4-byte Reload
	ldrb	r0, [r5]
	cbz	r0, .LBB11_11
@ %bb.10:                               @   in Loop: Header=BB11_3 Depth=1
	ldr.w	r0, [r4, #1072]
	ldr.w	r1, [r4, #1148]
	mov	r5, r6
	cmp	r1, r0
	ldr	r0, [sp, #16]                   @ 4-byte Reload
	ldr.w	r2, [r4, #1224]
	it	hi
	movhi	r5, r0
	ldr	r0, [r5, #8]
	ldr.w	r1, [r4, #1300]
	cmp	r2, r0
	ldr	r0, [sp, #12]                   @ 4-byte Reload
	it	hi
	movhi	r5, r0
	ldr	r0, [r5, #8]
	ldr.w	r2, [r4, #1376]
	cmp	r1, r0
	ldr	r0, [sp, #8]                    @ 4-byte Reload
	it	hi
	movhi	r5, r0
	ldr	r0, [r5, #8]
	cmp	r2, r0
	ldr	r0, [sp, #4]                    @ 4-byte Reload
	it	hi
	movhi	r5, r0
	ldr.w	r0, [r4, #1452]
	ldr	r1, [r5, #8]
	cmp	r0, r1
	ldr	r0, [sp]                        @ 4-byte Reload
	it	hi
	movhi	r5, r0
	.p2align	2
.LBB11_11:                              @   in Loop: Header=BB11_3 Depth=1
	ldr	r0, [r4]
	movs	r1, #0
	ldrb.w	r8, [r0, #3]
	mov	r0, r5
	movs	r2, #76
	bl	memset
	movs	r0, #1
	cmp.w	r9, #3
	strb	r0, [r5]
	str.w	r9, [r5, #4]
	strd	r11, r11, [r5, #16]
	str.w	r11, [r5, #24]
	bhi	.LBB11_2
@ %bb.12:                               @   in Loop: Header=BB11_3 Depth=1
	vmov	s0, r8
	vcvt.f32.u32	s0, s0
	vdiv.f32	s0, s0, s22
	vmul.f32	s0, s0, s24
	vadd.f32	s28, s0, s26
.LCPI11_16:
	tbb	[pc, r9]
@ %bb.13:
.LJTI11_0:
	.byte	(.LBB11_15-(.LCPI11_16+4))/2
	.byte	(.LBB11_17-(.LCPI11_16+4))/2
	.byte	(.LBB11_16-(.LCPI11_16+4))/2
	.byte	(.LBB11_14-(.LCPI11_16+4))/2
	.p2align	1
.LBB11_14:                              @   in Loop: Header=BB11_3 Depth=1
	vmul.f32	s0, s28, s31
	vmul.f32	s0, s0, s20
	vdiv.f32	s1, s17, s0
	vmul.f32	s0, s28, s29
	vmul.f32	s0, s0, s20
	vcvt.u32.f32	s0, s0
	vstr	s0, [r5, #12]
	vmov.f32	s0, s16
	bl	powf
	movw	r1, #37942
	movw	r0, #52429
	movt	r1, #48657
	movt	r0, #16204
	str	r1, [r5, #56]
	movw	r1, #34713
	str	r0, [r5, #24]
	movw	r0, #37942
	movt	r1, #49090
	movt	r0, #15889
	str	r1, [r5, #60]
	movw	r1, #13797
	str	r0, [r5, #48]
	movs	r0, #0
	movt	r1, #16183
	vstr	s0, [r5, #32]
	str	r0, [r5, #52]
	str	r1, [r5, #64]
	b	.LBB11_1
.LBB11_15:                              @   in Loop: Header=BB11_3 Depth=1
	vmul.f32	s0, s28, s30
	vmul.f32	s0, s0, s20
	vdiv.f32	s1, s17, s0
	vldr	s0, .LCPI11_11
	vmul.f32	s0, s28, s0
	vmul.f32	s0, s0, s20
	vcvt.u32.f32	s0, s0
	vstr	s0, [r5, #12]
	vmov.f32	s0, s16
	bl	powf
	vstr	s0, [r5, #28]
	vmov.f32	s0, s16
	vmov.f32	s1, s18
	str.w	r11, [r5, #36]
	bl	powf
	vstr	s0, [r5, #40]
	b	.LBB11_2
.LBB11_16:                              @   in Loop: Header=BB11_3 Depth=1
	vmul.f32	s0, s28, s27
	vmul.f32	s0, s0, s20
	vdiv.f32	s1, s17, s0
	vmul.f32	s0, s28, s25
	vmul.f32	s0, s0, s20
	vcvt.u32.f32	s0, s0
	vstr	s0, [r5, #12]
	vmov.f32	s0, s16
	bl	powf
	movw	r0, #38165
	movw	r1, #38165
	movt	r0, #15922
	movt	r1, #48818
	str	r0, [r5, #48]
	strd	r1, r0, [r5, #52]
	movw	r0, #27336
	movt	r0, #16132
	str	r0, [r5, #60]
	movw	r0, #65393
	movt	r0, #15963
	vstr	s0, [r5, #32]
	b	.LBB11_18
.LBB11_17:                              @   in Loop: Header=BB11_3 Depth=1
	vmul.f32	s0, s28, s21
	vmul.f32	s0, s0, s20
	vdiv.f32	s1, s17, s0
	vmul.f32	s0, s28, s19
	vmul.f32	s0, s0, s20
	vcvt.u32.f32	s0, s0
	vstr	s0, [r5, #12]
	vmov.f32	s0, s16
	bl	powf
	vmul.f32	s2, s28, s23
	vmul.f32	s2, s2, s20
	vdiv.f32	s1, s17, s2
	vstr	s0, [r5, #28]
	vmov.f32	s0, s16
	bl	powf
	movw	r0, #7009
	movw	r1, #7009
	movt	r0, #16166
	movt	r1, #49062
	str	r0, [r5, #48]
	strd	r1, r0, [r5, #52]
	movw	r0, #2124
	movt	r0, #49046
	str	r0, [r5, #60]
	movw	r0, #47577
	vstr	s0, [r5, #32]
	movt	r0, #16088
.LBB11_18:                              @   in Loop: Header=BB11_3 Depth=1
	str	r0, [r5, #64]
	movs	r0, #0
	b	.LBB11_1
.LBB11_19:
	ldr	r0, [r4, #4]
	ldr	r1, [sp, #20]                   @ 4-byte Reload
	add	r0, r1
	ldrb.w	r8, [r0, #64]
	cmp.w	r8, #255
	beq.w	.LBB11_54
@ %bb.20:
	ldrb.w	r12, [r4, #1520]
	cmp.w	r12, #0
	beq	.LBB11_24
@ %bb.21:
	ldrb.w	r0, [r4, #1521]
	cmp	r0, #2
	bne	.LBB11_24
@ %bb.22:
	ldr.w	r0, [r4, #1544]
	cmp	r0, #3
	beq	.LBB11_24
@ %bb.23:
	movs	r0, #3
	str.w	r0, [r4, #1544]
	movs	r0, #0
	strb.w	r0, [r4, #1521]
.LBB11_24:
	ldrb.w	r1, [r4, #1548]
	cbz	r1, .LBB11_28
@ %bb.25:
	ldrb.w	r0, [r4, #1549]
	cmp	r0, #2
	bne	.LBB11_28
@ %bb.26:
	ldr.w	r0, [r4, #1572]
	cmp	r0, #3
	beq	.LBB11_28
@ %bb.27:
	movs	r0, #3
	str.w	r0, [r4, #1572]
	movs	r0, #0
	strb.w	r0, [r4, #1549]
.LBB11_28:
	ldrb.w	r6, [r4, #1576]
	cbz	r6, .LBB11_32
@ %bb.29:
	ldrb.w	r0, [r4, #1577]
	cmp	r0, #2
	bne	.LBB11_32
@ %bb.30:
	ldr.w	r0, [r4, #1600]
	cmp	r0, #3
	beq	.LBB11_32
@ %bb.31:
	movs	r0, #3
	str.w	r0, [r4, #1600]
	movs	r0, #0
	strb.w	r0, [r4, #1577]
.LBB11_32:
	ldrb.w	r2, [r4, #1604]
	add.w	r3, r4, #1520
	addw	lr, r4, #1548
	add.w	r0, r4, #1576
	cmp	r2, #0
	addw	r2, r4, #1604
	beq	.LBB11_52
@ %bb.33:
	ldrb.w	r5, [r4, #1605]
	cmp	r5, #2
	bne	.LBB11_36
@ %bb.34:
	ldr.w	r5, [r4, #1628]
	cmp	r5, #3
	beq	.LBB11_36
@ %bb.35:
	movs	r5, #3
	str.w	r5, [r4, #1628]
	movs	r5, #0
	strb.w	r5, [r4, #1605]
.LBB11_36:
	cmp	r1, #0
	mov	r5, r0
	it	eq
	moveq	r5, lr
	cmp.w	r12, #0
	ite	eq
	moveq	r5, r3
	cmpne	r1, #0
	beq	.LBB11_53
@ %bb.37:
	cmp	r6, #0
	beq	.LBB11_53
@ %bb.38:
	ldr.w	r1, [r4, #1524]
	ldr.w	r6, [r4, #1552]
	ldr.w	r5, [r4, #1580]
	cmp	r6, r1
	it	lo
	movlo	r3, lr
	ldr	r1, [r3, #4]
	ldr.w	r6, [r4, #1608]
	cmp	r5, r1
	it	lo
	movlo	r3, r0
	ldr	r0, [r3, #4]
	cmp	r6, r0
	it	lo
	movlo	r3, r2
	mov	r5, r3
	b	.LBB11_53
	.p2align	2
@ %bb.39:
.LCPI11_17:
	.long	0x42fe0000                      @ float 127
	.p2align	2
@ %bb.40:
.LCPI11_18:
	.long	0x400ccccd                      @ float 2.20000005
	.p2align	2
@ %bb.41:
.LCPI11_19:
	.long	0x3eb33333                      @ float 0.349999994
	.p2align	2
@ %bb.42:
.LCPI11_20:
	.long	0x46742400                      @ float 15625
	.p2align	2
@ %bb.43:
.LCPI11_21:
	.long	0x3e6147ae                      @ float 0.219999999
	.p2align	2
@ %bb.44:
.LCPI11_22:
	.long	0x402df854                      @ float 2.71828175
	.p2align	2
@ %bb.45:
.LCPI11_23:
	.long	0xbaefacad                      @ float -0.00182857143
	.p2align	2
@ %bb.46:
.LCPI11_24:
	.long	0x3ee66666                      @ float 0.449999988
	.p2align	2
@ %bb.47:
.LCPI11_25:
	.long	0x3d75c28f                      @ float 0.0599999987
	.p2align	2
@ %bb.48:
.LCPI11_26:
	.long	0x3de147ae                      @ float 0.109999999
	.p2align	2
@ %bb.49:
.LCPI11_27:
	.long	0x3d0f5c29                      @ float 0.0350000001
	.p2align	2
@ %bb.50:
.LCPI11_28:
	.long	0x3f19999a                      @ float 0.600000024
	.p2align	2
@ %bb.51:
.LCPI11_29:
	.long	0x3e051eb8                      @ float 0.129999995
	.p2align	1
.LBB11_52:
	cmp	r1, #0
	it	eq
	moveq	r0, lr
	cmp.w	r12, #0
	it	eq
	moveq	r0, r3
	cmp	r6, #0
	it	eq
	moveq	r2, r0
	cmp	r1, #0
	it	eq
	moveq	r2, r0
	cmp.w	r12, #0
	it	eq
	moveq	r2, r0
	mov	r5, r2
.LBB11_53:
	mov	r0, r5
	movs	r1, #0
	movs	r2, #28
	movs	r6, #0
	bl	memset
	vmov	s0, r8
	vldr	s2, .LCPI11_14
	vcvt.f32.u32	s0, s0
	vadd.f32	s0, s0, s2
	vmov.f32	s2, #1.200000e+01
	vdiv.f32	s1, s0, s2
	movw	r0, #513
	strh	r0, [r5]
	ldr.w	r0, [r4, #1632]
	vmov.f32	s0, #2.000000e+00
	adds	r0, #1
	strb.w	r8, [r5, #2]
	str.w	r0, [r4, #1632]
	str	r0, [r5, #4]
	bl	powf
	vldr	s2, .LCPI11_15
	str	r6, [r5, #24]
	vmul.f32	s0, s0, s2
	vdiv.f32	s0, s0, s20
	movw	r1, #52429
	movt	r1, #52428
	vstr	s0, [r5, #12]
	ldr.w	r0, [r4, #2696]
	lsls	r0, r0, #2
	umull	r0, r1, r0, r1
	lsrs	r0, r1, #2
	str.w	r0, [r4, #2700]
.LBB11_54:
	add	sp, #24
	vpop	{d8, d9, d10, d11, d12, d13, d14, d15}
	add	sp, #4
	pop.w	{r8, r9, r10, r11}
	pop	{r4, r5, r6, r7, pc}
	.p2align	2
@ %bb.55:
.LCPI11_11:
	.long	0x3f333333                      @ float 0.699999988
.LCPI11_14:
	.long	0xc28a0000                      @ float -69
.LCPI11_15:
	.long	0x43dc0000                      @ float 440
.Lfunc_end11:
	.size	seq_do_step, .Lfunc_end11-seq_do_step
	.cantunwind
	.fnend
                                        @ -- End function
	.type	seq_do_step.map,%object         @ @seq_do_step.map
	.section	.rodata.cst16,"aM",%progbits,16
	.p2align	2, 0x0
seq_do_step.map:
	.long	0                               @ 0x0
	.long	1                               @ 0x1
	.long	2                               @ 0x2
	.long	3                               @ 0x3
	.size	seq_do_step.map, 16

	.ident	"Ubuntu clang version 18.1.3 (1ubuntu1)"
	.section	".note.GNU-stack","",%progbits
	.addrsig
	.eabi_attribute	30, 1	@ Tag_ABI_optimization_goals
